#ifndef __LY_P2S_H__
#define __LY_P2S_H__

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/cdev.h>
#include <linux/pci.h>
#include <linux/poll.h>
#include <linux/interrupt.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include <linux/sched.h>
#include <linux/dma-mapping.h>
#include <asm/io.h>
#include <linux/init.h>
#include <linux/types.h>
#include <linux/kdev_t.h>
#include <linux/device.h>
#include <linux/of.h>
#include <linux/of_irq.h>
#include <linux/delay.h>
#include <linux/irq.h> 
#include <linux/jiffies.h>
#include <linux/gpio.h>
#include <linux/acpi.h>
#include <config/gpiolib.h>
#include <linux/gpio/consumer.h>
#include <linux/gpio/driver.h>
#include <linux/kthread.h>
#include <linux/slab.h>
#include <linux/version.h>
#include <linux/ioctl.h>
#include <linux/jiffies.h>
#include <linux/memblock.h>
#include <linux/workqueue.h>
#include <linux/kfifo.h>
#include <linux/mutex.h>

#define MAJOR_VER 0
#define MINOR_VER 8
#define META_VER  1

#define DRIVER_NAME "pcie2srio_driver"
#define DEVICE_NAME "pcie2srio_device"
#define BUFFER_SIZE 256  
#define DDR_PHY_RV_LEN  (0x20000000)    // 512MB
#define DDR_PHY_RV_ADDR 0x80000000      // (0x2000000000 + 0x340000000)

#define KFIFO_SIZE_1K    1024

#define SIZE_1MB     (1024 * 1024)
#define OUTB_SIZE    (64 * SIZE_1MB)
#define INB_SIZE     (64 * SIZE_1MB)

#define TEST_NODE

#ifdef TEST_NODE
#define NODE_SIZE   (128 * SIZE_1MB)
#endif

#define P2S_BASE_ADDR    0x20000
#define P2S_INTR_REG     0x10

#define OUTB_CHIP_NUM     6
#define INB_CHIP_NUM     64

#define RIO_INB_SIZE   0x2000000  

#define GET_PHY_ADDR      0xA001
#define SET_FPGA_VAL      0xA002
#define GET_FPGA_VAL      0xA003
#define INIT_INBOUND      0xA004
#define GET_MSI_COUNT    0xA005
#define WAIT_DOORBELL     0xA006
#define GET_NODE_ADDR    0xA007

#define ERROR (-1)
#define OK    (0)

typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

struct pci_msi_device
{
    struct pci_dev *pdev;
    dev_t devt;
    struct cdev cdev;
    struct class *class;
    struct device *device;
    int irq;
    char buffer[BUFFER_SIZE];
    wait_queue_head_t wq;
    int data_available;
    void __iomem *iomap_bar0;

    unsigned long long outb_buff_phy_addr[OUTB_CHIP_NUM];
    void *outb_buff_vir_addr[OUTB_CHIP_NUM];

    unsigned long long inb_buff_phy_addr[INB_CHIP_NUM];
    void *inb_buff_vir_addr[INB_CHIP_NUM];

    unsigned long long node_buff_phy_addr[INB_CHIP_NUM];
    void *node_buff_vir_addr[INB_CHIP_NUM];

    struct semaphore  sem;

    struct semaphore  data_sem;
    atomic_t sem_count;    // 数据可用信号量
    wait_queue_head_t sem_wq; // 数据可用等待队列
    DECLARE_KFIFO(data_fifo, u32, KFIFO_SIZE_1K * 8); // 数据环形队列
//    struct kfifo data_fifo;
    struct mutex fifo_lock; // 保护队列的互斥锁
    struct work_struct work; // 工作队列项
    u32 drop_count;    // 中断计数
    wait_queue_head_t poll_wq; // poll等待队列
    u32 msi_count;
};

struct ly_p2s_inf{
    unsigned int offset;
    unsigned int val;
};

#endif 
