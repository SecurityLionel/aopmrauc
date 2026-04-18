/* ??: 0.5.20 */
#include "ly_p2s_v7.h"

struct pci_msi_device *pci_msi_dev;
//struct fpga_v7Data *fpgav7Data;
struct semaphore p2s_sem;

static char *cma_buffer;         // CMA?

static dma_addr_t cma_dma_addr;  // CMA?

size_t cma_alloc_size;    // ??
static char *inb_buffer;         // CMA?
static dma_addr_t inb_dma_addr;

unsigned int fpga_rd_reg(struct pci_msi_device *devs, unsigned int reg)
{
//     printk("rd_reg:%x\r\n",reg);
    return readl((devs->iomap_bar0) + reg);
 }

void fpga_wr_reg(struct pci_msi_device *devs, unsigned int reg, unsigned int data)
{
//    printk("wr_reg:%x\r\n",reg);
    writel(data, (devs->iomap_bar0) + reg);
}

unsigned int pcieRdReg(unsigned int offset)
{
    unsigned int val;

    if ((offset % 4) != 0) {
        pr_err("[%s ERROR]\n", __FUNCTION__);
        return -1;
    }

    val = fpga_rd_reg(pci_msi_dev, offset);

    return val;
}

void pcieWrReg(unsigned int offset, unsigned int val)
{
    fpga_wr_reg(pci_msi_dev, offset, val);
}

#if 1
static DECLARE_WAIT_QUEUE_HEAD(v7_wq);
static atomic_t v7_wq_flag = ATOMIC_INIT(0);

void msi_work(void)
{
    printk("%s: MSI Interrupt received!\n", DRIVER_NAME);
}

static irqreturn_t pci_msi_irq_handler(int irq, void *dev_id)
{
#if 0
    atomic_set(&v7_wq_flag, 1);
    wake_up(&v7_wq);

    msi_work();
    return IRQ_HANDLED;
#else
    struct pci_msi_device *dev = dev_id;
    up(&dev->v7_sem);

    msi_work();

    return IRQ_HANDLED;
#endif
}
#endif

#if 0
static ssize_t fpga_read(struct file *file, char __user *buf, size_t count, loff_t *offset) {
    if (!pci_msi_dev->data_available) {
        return 0;
    }

    if (copy_to_user(buf, pci_msi_dev->buffer, strlen(pci_msi_dev->buffer))) {
        return -EFAULT;
    }
    pci_msi_dev->data_available = 0;
    return strlen(pci_msi_dev->buffer);
}
#else
static ssize_t fpga_read(struct file *file, char __user *buf, size_t count, loff_t *offset)
{
    struct pci_msi_device *devs = pci_msi_dev;
    unsigned int reg, val;

#if 0
    if (count > cma_alloc_size) {
        pr_err("Write size exceeds CMA buffer size!\n");
        return -EINVAL;
    }

    if (copy_to_user(buf, cma_buffer, count)) {
        return -EFAULT;
    }

    pr_info("Copied %zu bytes from user space\n", count);
#else
    if(copy_from_user(&reg, buf, 4)){
        pr_err("copy_from_user failed!\n");
        return -EFAULT;
    }

    memset(buf, 0, 4);
    val = readl((devs->iomap_bar0) + reg);
    if (copy_to_user(buf, &val, 4)) {
        return -EFAULT;
    }

//    printk("reg:%x val:%x\n", reg, val);
#endif
    return count;
}
#endif

static ssize_t fpga_write(struct file *filp, const char __user *buf, size_t count, loff_t *pos) {
#if 0
    if (count > cma_alloc_size) {
        pr_err("Write size exceeds CMA buffer size!\n");
        return -EINVAL;
    }

    if (copy_from_user(cma_buffer, buf, count)) {
        pr_err("copy_from_user failed!\n");
        return -EFAULT;
    }

    pr_info("Copied %zu bytes from user space\n", count);
    // p2sRioWrite(0x5a,cma_dma_addr,0,count);
#else
    struct pci_msi_device *devs = pci_msi_dev;
    unsigned int reg, val;

    if (copy_from_user(&reg, buf, 4)) {
        pr_err("copy_from_user failed!\n");
        return -EFAULT;
    }

    if (copy_from_user(&val, buf + 4, 4)) {
        pr_err("copy_from_user failed!\n");
        return -EFAULT;
    }

//    printk("reg:%x val:%x\n", reg, val);

    writel(val, (devs->iomap_bar0) + reg);

#endif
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

static DEFINE_MUTEX(v7_mutex);
static long fpga_ioctl(struct file *filp, u32 cmd, unsigned long arg)
{
    struct pci_msi_device *dev  = pci_msi_dev;
    struct ly_v7_inf *p2sInf;
    int                rtn  = -1;
    unsigned int id, laddr, raddr, len;
    unsigned char *buf;

    if (down_interruptible(&dev->sem))
        return -ERESTARTSYS;

    p2sInf = kzalloc(sizeof(struct ly_v7_inf), GFP_KERNEL);
    if(!p2sInf){
            return rtn;
    }

    copy_from_user(p2sInf, (void __user *)arg, sizeof(struct ly_v7_inf));
    switch (cmd) {
        case GET_PHY_ADDR: {
            rtn = dev ->dma_buff_phy_addr;
            up(&dev->sem);
        } break;
        case SET_FPGA_VAL: {
            fpga_wr_reg(dev, p2sInf->offset,  p2sInf->val);
            up(&dev->sem);
        } break;
        case GET_FPGA_VAL: {
            rtn = fpga_rd_reg(dev, p2sInf->offset);
            up(&dev->sem);
        } break;
        case WAIT_MSI_INTR:
            up(&dev->sem);
            if(down_interruptible(&dev->v7_sem)){
                pr_err("down_interrupt failed\n");
            }
            rtn = 0;
        break;
        default:
            pr_err(DRIVER_NAME ": Invalid cmd %02x\n", cmd);
        break;
    }

    kfree(p2sInf);

    return rtn;
}

static int fpga_mmap(struct file *filp, struct vm_area_struct *vma)
{
    int           rtn  = -EINVAL;
    unsigned long long sz   = vma->vm_end - vma->vm_start;
    rtn = remap_pfn_range(vma, vma->vm_start,
                                              PFN_DOWN(pci_msi_dev->dma_buff_phy_addr + 0),
                                              sz, vma->vm_page_prot);
    return rtn;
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

#define FT_VENDOR_ID 			(0x17cd)
#define FT_DEVICE_ID0 			(0xdc16)
#define FT_DEVICE_ID1 			(0xdc08)
#define FT_DEVICE_ID2 			(0xdc01)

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
    peu0_ft1_pcie = pci_get_device(FT_VENDOR_ID,FT_DEVICE_ID1,NULL);
    printk("peu0_ft1_pcie:%x",peu0_ft1_pcie);
    peu0_ft2_pcie = pci_get_device(FT_VENDOR_ID,FT_DEVICE_ID2,NULL);
    printk("peu0_ft2_pcie:%x",peu0_ft2_pcie);

#if 1
    peu1_ft0_pcie = pci_get_device(FT_VENDOR_ID,FT_DEVICE_ID0,peu0_ft0_pcie);
    printk("peu1_ft0_pcie:%x",peu1_ft0_pcie);
    pdev = peu1_ft0_pcie;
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
        u16 setSize = 0; /* ??128 */

        int pos;
        unsigned short pcie_dev_ctrl;


        pos = pci_find_capability(pdev, PCI_CAP_ID_EXP);
        if (pos) {
        pci_read_config_word(pdev,
                        pos + PCI_EXP_DEVCTL,
                        &pcie_dev_ctrl);
        printk("pcie_dev_ctrl:%x\r\n",pcie_dev_ctrl);
        pci_write_config_word(pdev,
                        pos + PCI_EXP_DEVCTL,0x1930);
    }
    set_ft_payload();
        return OK;
}

static int pci_msi_probe(struct pci_dev *pdev, const struct pci_device_id *id) {
    int ret;

    pci_msi_dev = kzalloc(sizeof(struct pci_msi_device), GFP_KERNEL);
    if (!pci_msi_dev)
        return -ENOMEM;

    struct pci_msi_device *dev = pci_msi_dev;
    dev->pdev = pdev;
    ret = pci_enable_device(pdev);
    if (ret) {
        goto out1;
    }

    ret = pci_request_region(pdev, 0, DRIVER_NAME);
    if (ret) {
        goto out2;
    }
    dev->iomap_bar0 = pci_ioremap_bar(pdev, 0);
    ret = pci_enable_msi(pdev);
    if (ret < 0) {
        goto out3;
    }

    dev->irq = pdev->irq;

    ret = request_irq(dev->irq, pci_msi_irq_handler, 0, DRIVER_NAME, dev);
    if (ret) {
        goto out4;
    }

    printk(KERN_INFO "request_irq:%d complete\r\n", dev->irq);

    init_waitqueue_head(&dev->wq);

    ret = fpga_chrdev_init(dev);
    if (ret) {
        goto out5;
    }

    pci_set_master(pdev);

    sema_init(&dev->sem, 1);
    sema_init(&dev->v7_sem, 0);

    printk(KERN_INFO "%s: Device initialized successfully!\n", DRIVER_NAME);
    return 0;
out5:
    free_irq(dev->irq,dev);
out4:
    pci_disable_msi(pdev);
out3:
    iounmap(dev->iomap_bar0);
//    iounmap(dev->iomap_bar1);
out2:
    pci_disable_device(pdev);
out1:
    kfree(dev);
    return ret;
}


static void pci_msi_remove(struct pci_dev *pdev) {
    device_destroy(pci_msi_dev->class, pci_msi_dev->devt);
    class_destroy(pci_msi_dev->class);
    unregister_chrdev_region(pci_msi_dev->devt, 1);
    cdev_del(&pci_msi_dev->cdev);

    free_irq(pdev->irq,pci_msi_dev);
    pci_disable_msi(pdev);
    resource_size_t bar0= pci_resource_start(pdev, 0);
    unsigned long barsize = pci_resource_len(pdev, 0);
    iounmap(pci_msi_dev->iomap_bar0);
//    iounmap(pci_msi_dev->iomap_bar1);

    release_mem_region(bar0, barsize);
    pci_disable_device(pdev);
    //    iounmap(pci_msi_dev->dma_buff_vir_addr);
    //   kfree(fpgav7Data);

#if 0
    if(cma_buffer){
         dma_free_coherent(&pdev->dev,CMA_SIZE_BYTES,cma_buffer,cma_dma_addr);
    }
#endif

    kfree(pci_msi_dev);

    printk(KERN_INFO "%s: Device removed.\n", DRIVER_NAME);
}



#define PCI_VENDOR_ID 0x10ee
#define PCI_DEVICE_ID 0x7038 /* K7-7028, V7-7018 */
#define PCI_DEVICE_ID1 0x7018 /* K7-7028, V7-7018 */

static const struct pci_device_id pci_msi_ids[] = {
    { PCI_DEVICE(PCI_VENDOR_ID, PCI_DEVICE_ID), },
	 { PCI_DEVICE(PCI_VENDOR_ID, PCI_DEVICE_ID1), },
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


