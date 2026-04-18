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

#define DRIVER_NAME "ly_v7_driver"
#define DEVICE_NAME "ly_v7_device"
#define BUFFER_SIZE 256
#define DDR_PHY_RV_LEN  (0x20000000)    // 512MB
#define DDR_PHY_RV_ADDR 0x80000000      // (0x2000000000 + 0x340000000)

#define CMA_SIZE_MB    36       // CMA¿¿256MB
#define CMA_SIZE_BYTES (CMA_SIZE_MB * 1024 * 1024)

#define RIO_INB_SIZE   0x2000000

#define GET_PHY_ADDR     0xA001
#define SET_FPGA_VAL     0xA002
#define GET_FPGA_VAL     0xA003
#define WAIT_MSI_INTR    0xA004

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
    void __iomem *iomap_bar1;
    unsigned long long dma_buff_phy_addr;
    void *dma_buff_vir_addr;
    struct semaphore  sem;
    struct semaphore  v7_sem;
};

#if 0
struct ly_p2s_inf{
    unsigned int id;
    unsigned int laddr;
    unsigned int raddr;
    unsigned int len;
    unsigned char *buf;
};
#else
struct ly_v7_inf{
    unsigned int offset;
    unsigned int val;
};
#endif

#endif
