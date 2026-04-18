/* 版本信息: 1.4 */
#include "ly_p2s.h"

struct pci_msi_device *pci_msi_dev;

struct semaphore p2s_sem;

static char *outb_buffer[OUTB_CHIP_NUM];
static dma_addr_t outb_dma_addr[OUTB_CHIP_NUM];

static char *inb_buffer[INB_CHIP_NUM];
static dma_addr_t inb_dma_addr[INB_CHIP_NUM];

#if 1
static irqreturn_t pci_msi_irq_handler(int irq, void *dev_id) 
{
    struct pci_msi_device *dev = dev_id;   //pci_msi_dev;
    unsigned int db_val, ret;

    // 从fpga取门铃值
    db_val = readl((dev->iomap_bar0) + P2S_BASE_ADDR + P2S_INTR_REG * 4);

    // 记录是否发生数据覆盖事件
#if 0
    if(kfifo_len(&dev->data_fifo) >= 4 * KFIFO_SIZE_1K){
        dev->drop_count++;
        printk("FIFO full, overwriting old data\n");
    }
#else
    if(kfifo_is_full(&dev->data_fifo)){
        dev->drop_count++;
        printk("FIFO full, overwriting old data\n");
    }
#endif

    // 新数据入队列
    ret = kfifo_in(&dev->data_fifo, &db_val, 1);
    if(ret == 0){
//        pr_err("unexpected kfifo_in error:%d\n", ret);
    }

    up(&dev->data_sem);
    dev->msi_count++;

//    printk("%d\n", dev->msi_count);
    return IRQ_HANDLED;  
}
#else
static void work_handler(struct work_struct *work)
{
    struct pci_msi_device *dev = pci_msi_dev;
    unsigned int db_val;
    unsigned int fifo_len;
    int ret;
   
    printk("%s %d\n", __FUNCTION__, __LINE__);

    // 1. 增加计数信号量
    atomic_inc(&dev->sem_count);
    
    // 2. 获取db value
    db_val = readl((dev->iomap_bar0) + 0x20000 + 0x10 * 4);

    // 3. 将dbVal放入队列
    mutex_lock(&dev->fifo_lock);

    fifo_len = kfifo_len(&dev->data_fifo);
    if(fifo_len >= 4 * KFIFO_SIZE_1K){
        pr_info("FIFO FULL, overwriting old data\n");
    }

    // 使用kfifo_in覆盖旧数据
    ret = kfifo_in(&dev->data_fifo, &db_val, sizeof(db_val));
    if(ret != sizeof(db_val)){
        pr_err("unexpected kfifo_in error:%d\n", ret);
    }

    mutex_unlock(&dev->fifo_lock);
    
    // 唤醒等待的进程（read和poll）
    wake_up_interruptible(&dev->sem_wq);
    wake_up_interruptible(&dev->poll_wq);
}

static irqreturn_t pci_msi_irq_handler(int irq, void *dev_id)
{
    struct pci_msi_device *dev = pci_msi_dev;

    printk("%s: MSI Interrupt received!\n", DRIVER_NAME);

    // 调度工作队列处理
    schedule_work(&dev->work);

    return IRQ_HANDLED;
}
#endif

static int cnt = 0;
static ssize_t fpga_read(struct file *file, char __user *buf, size_t count, loff_t *offset) 
{
#if 0
    struct pci_msi_device *dev = pci_msi_dev;
    unsigned int db_val;
    int ret;

   // printk("%d\n", cnt++);

    // 等待数据可用
    if(down_interruptible(&dev->data_sem)){
        pr_err("down_interruptible failed\n");
        return -ERESTARTSYS;
    }

    if(!kfifo_out(&dev->data_fifo, &db_val, 1)){
        pr_err("kfifo_out failed\n");
        return -EIO;
    }

    // 复制到用户空间
    if(put_user(db_val, (unsigned int __user *)buf)){
        pr_err("put_user err: value=%u\n", db_val);
        return -EFAULT;
    }

    return count;
#else
    if (count > OUTB_SIZE) {
        pr_err("Write size exceeds CMA buffer size!\n");
        return -EINVAL;
    }

    int index = 0;

    if(copy_from_user(&index, buf, 4)){
        pr_err("copy_from_user failed!\n");
        return -EFAULT;
    }

    if(copy_to_user(buf, outb_buffer[index], count)) {
        return -EFAULT;
    }
#endif

    return count;
}

static unsigned int pcie_char_poll(struct file *filp, poll_table *wait)
{
    struct pci_msi_device *dev = pci_msi_dev;
    unsigned int mask = 0;
    
    poll_wait(filp, &dev->poll_wq, wait);
    
    mutex_lock(&dev->fifo_lock);
    if (!kfifo_is_empty(&dev->data_fifo)) {
        mask |= POLLIN | POLLRDNORM;  // 有数据可读
    }
    mutex_unlock(&dev->fifo_lock);
    
    return mask;
}

static ssize_t fpga_write(struct file *filp, const char __user *buf, size_t count, loff_t *pos)
{
    int index = 0;

    if (count > 256 * 1024 * 1024) {
        pr_err("Write size exceeds CMA buffer size!\n");
        return -EINVAL;
    }

    if (copy_from_user(outb_buffer, buf, count)) {
        pr_err("copy_from_user failed!\n");
        return -EFAULT;
    }

//    pr_info("Copied %zu bytes from user space--\n", count);

    return count;
}

static unsigned int fpga_poll(struct file *filp, struct poll_table_struct *wait) {  
    unsigned int mask=0;
    poll_wait(filp, &pci_msi_dev->wq, wait); 
    if(pci_msi_dev->data_available == 1){
        mask = POLLIN | POLLRDNORM;
        pci_msi_dev->data_available = 0;
    }      
    return mask; 
}

static DEFINE_MUTEX(db_mutex);
static long fpga_ioctl(struct file *filp, u32 cmd, unsigned long arg)
{
    struct pci_msi_device *dev  = pci_msi_dev;
    struct ly_p2s_inf *p2sInf;
    int                rtn  = -1;
    unsigned int id, laddr, raddr, len, index;
    unsigned char *buf;
    int i;

    if (down_interruptible(&dev->sem))
        return -ERESTARTSYS;
    
    p2sInf = kzalloc(sizeof(struct ly_p2s_inf), GFP_KERNEL);
    if(!p2sInf){
	    return rtn;
    }

    copy_from_user(p2sInf, (void __user *)arg, sizeof(struct ly_p2s_inf));

    switch (cmd) {
        case GET_PHY_ADDR: {
            index = p2sInf->val;
            if(dev ->outb_buff_phy_addr[index] == 0){
                rtn = -1;
            }else{
                p2sInf->offset = dev ->outb_buff_phy_addr[index] >> 32;
                p2sInf->val    = dev ->outb_buff_phy_addr[index] & 0xFFFFFFFF;
                if(copy_to_user((void __user *)arg, p2sInf, sizeof(struct ly_p2s_inf))){
                    pr_err("ERR:    GET_PHY_ADDR\n");
                    up(&dev->sem);
                    break;
                }
//                printk("DBG:    outbound addr:%llx\n", (p2sInf->offset << 32) | p2sInf->val);
                rtn = 1;
            }
            up(&dev->sem);
        } break;
        case INIT_INBOUND:{
            index = p2sInf->val;
            
            p2sInf->offset = inb_dma_addr[index] >> 32;
            p2sInf->val    = inb_dma_addr[index] & 0xFFFFFFFF;
            if(copy_to_user((void __user *)arg, p2sInf, sizeof(struct ly_p2s_inf))){
                pr_err("ERR:    INIT_INBOUND\n");            
                up(&dev->sem);
                break;
            }

            rtn   = 1;
            up(&dev->sem);
        }break;
        case GET_NODE_ADDR:
        index = p2sInf->val;

        p2sInf->offset = dev->node_buff_phy_addr[index] >> 32;
        p2sInf->val    = dev->node_buff_phy_addr[index] & 0xFFFFFFFF;
        if(copy_to_user((void __user *)arg, p2sInf, sizeof(struct ly_p2s_inf))){
            pr_err("ERR:    GET_NODE_ADDR\n");
            up(&dev->sem);
            break;
        }

        rtn   = 1;
        up(&dev->sem);
        break;
        case GET_MSI_COUNT:
            p2sInf->offset = dev->data_sem.count;
            p2sInf->val    = dev->msi_count;
            if(copy_to_user((void __user *)arg, p2sInf, sizeof(struct ly_p2s_inf))){
                pr_err("ERR:    GET_DROP_COUNT\n");            
                up(&dev->sem);
                break;
            }
            up(&dev->sem);
        break;
        default:
            pr_err(DRIVER_NAME ": Invalid cmd %02x\n", cmd);
            up(&dev->sem);
        break;
    }
    kfree(p2sInf);

    return rtn;
}

static int fpga_mmap(struct file *filp, struct vm_area_struct *vma)
{
    int index = 0;
    int rtn  = -EINVAL;
    unsigned long offset = vma->vm_pgoff << PAGE_SHIFT;
    unsigned long long sz   = vma->vm_end - vma->vm_start;

    {
        index = offset / INB_SIZE;

        printk("@@@@@@@@@@@@@@@@@index:%d vm_pgoff:%x offset:%x\n", index, vma->vm_pgoff, offset);

//        vma->vm_page_prot = pgprot_noncached(vma->vm_page_prot);
        rtn = remap_pfn_range(vma, vma->vm_start,
                              PFN_DOWN(inb_dma_addr[index] + 0),
                              sz, vma->vm_page_prot);
        if(rtn < 0){
            pr_err("no.0 remap_pfn_range err\n");
        }

    }
}

static int fpga_open(struct inode *inode, struct file *filp)
{
    return 0;
}
static int fpga_close(struct inode *inode, struct file *filp)
{
    return 0;
}
static const struct file_operations fops = {  
    .owner = THIS_MODULE,  
    .read = fpga_read,  
    .poll = fpga_poll,  
    .write = fpga_write,
    .unlocked_ioctl = fpga_ioctl,
    .mmap           = fpga_mmap,
    .open           = fpga_open,
    .release        = fpga_close,
};  

static int fpga_chrdev_init(struct pci_msi_device *dev)
{
    int ret; 
    ret = alloc_chrdev_region(&dev->devt, 0, 1, DRIVER_NAME);
    if (ret < 0) {  
        return -1;
    }  
    dev->cdev.owner = THIS_MODULE;
    cdev_init(&dev->cdev, &fops);
    ret = cdev_add(&dev->cdev, dev->devt, 1);
    if (ret)
        unregister_chrdev_region(dev->devt, 1);

    dev->class = class_create(THIS_MODULE, DRIVER_NAME);
    if (IS_ERR(dev->class)) {
        ret = PTR_ERR(dev->class);
        unregister_chrdev_region(dev->devt, 1);
        cdev_del(&dev->cdev);
        return -1;
    }

    dev->device = device_create(dev->class, NULL, dev->devt, NULL, DRIVER_NAME);
    if (IS_ERR(dev->device)) {
        ret = PTR_ERR(dev->device);
        class_destroy(dev->class);
        unregister_chrdev_region(dev->devt, 1);
        cdev_del(&dev->cdev);
        return -1;
    }
    return 0;
}

#define PEX_8748_VENDORID       (0x10b5)
#define PEX_8748_DEVICEID       (0x8748)

void set_pex_payload_256(void)
{
    u16 regv = 0;
    struct pci_dev* peu0_ft0_pcie;
    struct pci_dev* last;

    int pos;
    unsigned short pcie_dev_ctrl;
    struct pci_dev *pdev;

    peu0_ft0_pcie = pci_get_device(PEX_8748_VENDORID, PEX_8748_DEVICEID, NULL);
    printk("peu0_ft0_pcie:%llx", peu0_ft0_pcie);

    pdev = peu0_ft0_pcie;
    printk("pdev:%d %d\r\n",pdev->bus->number,pdev->devfn);
    pos = pci_find_capability(pdev, PCI_CAP_ID_EXP);
    if (pos) {
        pci_read_config_word(pdev,
            pos + PCI_EXP_DEVCTL,
            &pcie_dev_ctrl);
        printk("pex_pcie_dev_ctrl:%x\r\n", pcie_dev_ctrl);
        pci_write_config_word(pdev,
             pos + PCI_EXP_DEVCTL,0x2830);
        pci_read_config_word(pdev,
        	pos + PCI_EXP_DEVCTL,
        	&pcie_dev_ctrl);
        printk("pex_pcie_dev_ctrl:%x\r\n",pcie_dev_ctrl);
    }
    #if 1
     int count = 0;
    while(peu0_ft0_pcie)
    {
      last = peu0_ft0_pcie;
      if(last->devfn == 136)  //dev = 0x11
           break;
      peu0_ft0_pcie = pci_get_device(PEX_8748_VENDORID, PEX_8748_DEVICEID, last);
      printk("peu0_ft0_pcie:%llx", peu0_ft0_pcie);
  
      pdev = peu0_ft0_pcie;
      printk("pdev:%d %d\r\n",pdev->bus->number,pdev->devfn);
      if(pdev->devfn == 8)   //dev = 1
      {
        pos = pci_find_capability(pdev, PCI_CAP_ID_EXP);
        if (pos) {
            pci_read_config_word(pdev,
                pos + PCI_EXP_DEVCTL,
                &pcie_dev_ctrl);
            printk("pex_pcie_dev_ctrl0:%x\r\n", pcie_dev_ctrl);
            pci_write_config_word(pdev,
                 pos + PCI_EXP_DEVCTL,0x2830);
            pci_read_config_word(pdev,
            	pos + PCI_EXP_DEVCTL,
            	&pcie_dev_ctrl);
            printk("pex_pcie_dev_ctrl1:%x\r\n",pcie_dev_ctrl);
  
        }
      }
      count++;
      if(count > 10)
          break;
    }
    #endif
}

#define FT_VENDOR_ID 			(0x17cd)
#define FT_DEVICE_ID0 			(0xfc16)
#define FT_DEVICE_ID1 			(0xfc08)
#define FT_DEVICE_ID2 			(0xfc01)

void set_ft_payload(void)
{
    u16 regv = 0;
    struct pci_dev* peu0_ft0_pcie,*peu0_ft1_pcie,*peu0_ft2_pcie;
    struct pci_dev* peu1_ft0_pcie,*peu1_ft1_pcie,*peu1_ft2_pcie;
    int pos;
    unsigned short pcie_dev_ctrl;
    struct pci_dev *pdev;

    peu0_ft0_pcie = pci_get_device(FT_VENDOR_ID,FT_DEVICE_ID0,NULL);
    printk("peu0_ft0_pcie:%x",peu0_ft0_pcie);
  
#if 1
    pdev = peu0_ft0_pcie;
    pos = pci_find_capability(pdev, PCI_CAP_ID_EXP);
    if (pos) {
        pci_read_config_word(pdev,
            pos + PCI_EXP_DEVCTL,
            &pcie_dev_ctrl);
        printk("ft_pcie_dev_ctrl:%x\r\n",pcie_dev_ctrl);
        pci_write_config_word(pdev,
             pos + PCI_EXP_DEVCTL,0x1930);
        pci_read_config_word(pdev,
        	pos + PCI_EXP_DEVCTL,
        	&pcie_dev_ctrl);
        printk("ft0_pcie_dev_ctrl:%x\r\n",pcie_dev_ctrl);
    }
#endif
}

int setPciePayload(struct pci_dev *pdev,int payloadSize)
{
	int regBase;
	u16 regv = 0;
	u32 data;
	int busNo;
	int devNo;
	int funcNo;
	u16 setSize = 0;

	int pos;
	unsigned short pcie_dev_ctrl;


	pos = pci_find_capability(pdev, PCI_CAP_ID_EXP);
	if (pos) {
        pci_read_config_word(pdev,
			pos + PCI_EXP_DEVCTL,
			&pcie_dev_ctrl);
        printk("pcie_dev_ctrl:%x\r\n",pcie_dev_ctrl);
        pci_write_config_word(pdev,
			pos + PCI_EXP_DEVCTL, 0x1930);
    }
    set_ft_payload();
	return OK;
}

static int pci_msi_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
    int i, ret;

    pci_msi_dev = kzalloc(sizeof(struct pci_msi_device), GFP_KERNEL);  
    if (!pci_msi_dev)  
        return -ENOMEM;  

    struct pci_msi_device *dev = pci_msi_dev;
    dev->pdev = pdev;  
    ret = pci_enable_device(pdev);  
    if (ret) {
//        goto out1;
        return ret;
    }  

    ret = pci_request_region(pdev, 0, DRIVER_NAME);  
    if (ret) {
//        goto out2;
        return ret;
    }  
    dev->iomap_bar0 = pci_ioremap_bar(pdev, 0);
    pr_info("1. pcie dev bar0 addr:0x%llx\n", dev->iomap_bar0);
//    ret = pci_enable_msi(pdev);
//    if (ret < 0) {
////        goto out3;
//        return ret;
//    }

//    readl((dev->iomap_bar0) + P2S_BASE_ADDR + P2S_INTR_REG * 4);

    ret = fpga_chrdev_init(dev);
    if (ret) {
//        goto out4;
        return ret;
    }

#if 0
    outb_buffer = dma_alloc_coherent(&pdev->dev, OUTB_SIZE, &outb_dma_addr, GFP_KERNEL);

    if (!outb_buffer) {
        pr_err("Failed to allocate CMA memory!\n");
//        goto out4;
        return 0;
    }

    pr_info("2. OUTB allocated: Virt=%p, Phys=%pad, Size=%zuMB\n", outb_buffer, &outb_dma_addr, OUTB_SIZE / (1024*1024));
#endif

    for(i = 0; i < INB_CHIP_NUM; i++)
    {
       inb_buffer[i] = dma_alloc_coherent(&dev->pdev->dev, INB_SIZE, &inb_dma_addr[i], GFP_KERNEL | GFP_DMA);

        if (!inb_buffer[i]) {
            pr_err("Failed to allocate %d inbound memory!\n", i);
            while(--i >= 0){
                dma_free_coherent(&pdev->dev, INB_SIZE, inb_buffer[i], inb_dma_addr[i]);
            }
            break;
        }

        pr_info("2. %d MEM allocated: Virt=%p, Phys=%pad, Size=%zuMB\n", i, inb_buffer[i], &inb_dma_addr[i], INB_SIZE / (1024*1024));
    }

    for(i = 0; i < OUTB_CHIP_NUM; i++)
    {   
        outb_dma_addr[i] = inb_dma_addr[8 + i];
        outb_buffer[i] = inb_buffer[8 + i];

        dev->outb_buff_phy_addr[i] = outb_dma_addr[i];
        dev->outb_buff_vir_addr[i] = outb_buffer[i];
    }
//    for(i = 0; i < INB_CHIP_NUM; i++){
//        dev->node_buff_vir_addr[i] = dma_alloc_coherent(&dev->pdev->dev, NODE_SIZE, &dev->node_buff_phy_addr[i], GFP_KERNEL | GFP_DMA);
//        if (!dev->node_buff_vir_addr[i]) {
//            pr_err("Failed to allocate %d node buffer memory!\n", i);
//            while(--i >= 0){
//                dma_free_coherent(&pdev->dev,NODE_SIZE,dev->node_buff_vir_addr[i], dev->node_buff_phy_addr[i]);
//            }
//            goto out6;
//        }

//        pr_info("4. %d NODE BUF allocated: Virt=%p, Phys=%pad, Size=%zuMB\n", \
//                i, dev->node_buff_vir_addr[i], &dev->node_buff_phy_addr[i], NODE_SIZE / (1024*1024));
//    }

    sema_init(&dev->sem, 1);
    sema_init(&dev->data_sem, 0);

    for(i = 0; i < INB_CHIP_NUM; i++){
        dev->inb_buff_phy_addr[i] = inb_dma_addr[i];
        dev->inb_buff_vir_addr[i] = inb_buffer[i];
    }

    setPciePayload(pdev,256);
    set_pex_payload_256();

    atomic_set(&dev->sem_count, 0);
    dev->drop_count = 0;
    dev->msi_count  = 0;
    init_waitqueue_head(&dev->sem_wq);
    init_waitqueue_head(&dev->poll_wq);
    mutex_init(&dev->fifo_lock);

    INIT_KFIFO(dev->data_fifo);

    dev->irq = pdev->irq;

//    ret = request_irq(dev->irq, pci_msi_irq_handler, 0, DRIVER_NAME, dev);
//    if (ret) {
////        goto out7;
//        return ret;
//    }

//    printk("4. request_irq complete\r\n");

    pci_set_master(pdev);

    printk(KERN_INFO "%s: Device initialized successfully!\n", DRIVER_NAME);  

    return ret;
}  


static void pci_msi_remove(struct pci_dev *pdev) {
    int i = 0;

    device_destroy(pci_msi_dev->class, pci_msi_dev->devt);
    class_destroy(pci_msi_dev->class);
    unregister_chrdev_region(pci_msi_dev->devt, 1);
    cdev_del(&pci_msi_dev->cdev);

//    free_irq(pdev->irq,pci_msi_dev);
//    pci_disable_msi(pdev);
    resource_size_t bar0= pci_resource_start(pdev, 0);
    unsigned long barsize = pci_resource_len(pdev, 0);
    iounmap(pci_msi_dev->iomap_bar0);

    release_mem_region(bar0, barsize);
    pci_disable_device(pdev);

//    if(outb_buffer){
//          dma_free_coherent(&pdev->dev, OUTB_SIZE, outb_buffer, outb_dma_addr);
//     }

    for(; i < INB_CHIP_NUM; i++){
        if(inb_buffer[i]){
            dma_free_coherent(&pdev->dev, INB_SIZE, inb_buffer[i], inb_dma_addr[i]);
        }
    }

//    for(i = 0; i < INB_CHIP_NUM; i++){
//        if(pci_msi_dev->node_buff_vir_addr[i]){
//            dma_free_coherent(&pdev->dev, NODE_SIZE, pci_msi_dev->node_buff_vir_addr[i], pci_msi_dev->node_buff_phy_addr[i]);
//        }
//    }

    kfree(pci_msi_dev);  

    printk(KERN_INFO "%s: Device removed.\n", DRIVER_NAME);  
}  



#define PCI_VENDOR_ID 0x10ee
#define PCI_DEVICE_ID 0x7028 /* K7-7028, V7-7018 */
#define PCI_DEVICE_ID_1 0xFFFF /* K7-7024, V7-7023 */
#define PCI_DEVICE_ID_2 0xFFFF /* K7-7024, V7-7023 */
static const struct pci_device_id pci_msi_ids[] = {  
    { PCI_DEVICE(PCI_VENDOR_ID, PCI_DEVICE_ID), },   
    { PCI_DEVICE(PCI_VENDOR_ID, PCI_DEVICE_ID_1), }, 
    { PCI_DEVICE(PCI_VENDOR_ID, PCI_DEVICE_ID_2), },
    { 0, }  
};  

MODULE_DEVICE_TABLE(pci, pci_msi_ids);  

static struct pci_driver pci_msi_driver = {  
    .name = DRIVER_NAME,  
    .id_table = pci_msi_ids,  
    .probe = pci_msi_probe,  
    .remove = pci_msi_remove,  
};  

static int __init pci_msi_init(void) {  
    return pci_register_driver(&pci_msi_driver);  
}  

static void __exit pci_msi_exit(void) {  
    pci_unregister_driver(&pci_msi_driver);  
}  


module_init(pci_msi_init);  
module_exit(pci_msi_exit);  

MODULE_LICENSE("GPL"); 
MODULE_AUTHOR("YZHOU");   
