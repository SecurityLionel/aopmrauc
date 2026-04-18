#include "v7Api.h"

static int fd;
static unsigned int physAddr;

// 版本号
const char *__sf2064_v7_version__ = "1.2";

unsigned int initV7(void)
{
    fd = open(V7_PATH, O_RDWR);
    if (fd < 0)
    {
        printf("Failed to open device");
        return -1;
    }

    physAddr = 0;
    //    physAddr = ioctl(fd, GET_PHY_ADDR, NULL);
    //    if(!physAddr){
    //        printf("Failed to open device");
    //        return -1;
    //    }

    return physAddr;
}

void manulMsi()
{
    v7_pcieWrReg(V7_MSI_MODULE + MSI_MUAL, 1);
}

int setV7Msi(char sel, unsigned short irqVector, char en)
{
    if (sel > 1)
    {
        printf("ERR:     msi sel is err. you should use 1 or 0!!!! \n");
        return -1;
    }

    if (en > 1)
    {
        printf("ERR:     msi en is err. you should use 1 or 0!!!! \n");
        return -1;
    }
    else if (en == 0)
    {
        printf("INF:     msi interrupt is disabled!!!!\n");
        //        return 0;
    }

    /* MSI选择 */
    v7_pcieWrReg(V7_MSI_MODULE + MSI_SEL, sel);

    /* MSI中断向量号 */
    v7_pcieWrReg(V7_MSI_MODULE + MSI_VECTOR, irqVector);

    /* 使能 */
    v7_pcieWrReg(V7_MSI_MODULE + MSI_EN, en);

    printf("INF:     msi interrupt is enabled!!!!\n");

    return 0;
}

void getMsiConf()
{
    printf("sel:%d irq:%d en:%d\n", v7_pcieRdReg(V7_MSI_MODULE + MSI_SEL),
           v7_pcieRdReg(V7_MSI_MODULE + MSI_VECTOR),
           v7_pcieRdReg(V7_MSI_MODULE + MSI_EN));
}

void destroyV7Fd(void)
{
    close(fd);
}

int v7_pcieRdReg(unsigned int offset)
{
    struct ly_v7_inf v7;

    v7.offset = offset;
    v7.val = 0;

    if (read(fd, &v7, 4))
    {
        return v7.offset;
    }

    return -1;
}

void v7_pcieWrReg(unsigned int offset, unsigned int val)
{
    struct ly_v7_inf v7;

    v7.offset = offset;
    v7.val = val;

    if (write(fd, &v7, 8))
    {
        return 1;
    }

    return -1;
}

int switchClockType(unsigned char sw)
{
    if (sw > 1)
    {
        printf("switch is err\n");

        return -1;
    }

    v7_pcieWrReg(0, sw);

    return sw;
}

int getMsiRegVal(unsigned int offset)
{
    return v7_pcieRdReg(V7_MSI_MODULE + offset);
}

int waitV7MsiIntr(void)
{
    return ioctl(fd, WAIT_MSI_INTR, NULL);
    //    return read(fd, NULL, 4);
}

void getV7Version(void)
{
    int version = -1;
    int year, mon, day, hour, min, sec;

    version = v7_pcieRdReg(V7_SYS_TOP_BASE + V7_FPGA_VERSION);
    if (version < 0)
    {
        printf("ERR:    invalid v7 program version\n");
        return;
    }

    year = v7_pcieRdReg(V7_SYS_TOP_BASE + V7_COMPILE_YEAR_H);
    year <<= 8;
    year |= v7_pcieRdReg(V7_SYS_TOP_BASE + V7_COMPILE_YEAR_L);

    mon = v7_pcieRdReg(V7_SYS_TOP_BASE + V7_COMPILE_MONTH);
    day = v7_pcieRdReg(V7_SYS_TOP_BASE + V7_COMPILE_DAY);
    hour = v7_pcieRdReg(V7_SYS_TOP_BASE + V7_COMPILE_HOUR);
    min = v7_pcieRdReg(V7_SYS_TOP_BASE + V7_COMPILE_MINU);
    sec = v7_pcieRdReg(V7_SYS_TOP_BASE + V7_COMPILE_SEC);

    printf("DBG:    V7 PROGRAM VERSION:  %x\n", version);
    printf("DBG:    V7 COMPILE TIMEINFO: %04x-%02x-%02x %02x:%02x:%02x\n", year, mon, day, hour, min, sec);
}

unsigned int getLockStatus(void)
{
    return v7_pcieRdReg(LOCK_STATUS);
}

char getV7Temp(double *temprature)
{
    int regVal = 0;

    regVal = v7_pcieRdReg(0x10020);
    regVal &= 0xFFF;
    *temprature = (double)regVal;

    *temprature *= 503.975;
    *temprature /= 4096;
    *temprature -= 273.15;

    if (*temprature)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

void clearRtmChannelRate(void)
{
    v7_pcieWrReg(V7_GTX_MONITOR + CHx_RATE_CLEAR, 1);
}

void getRtmChannelStatus(struct rtmFlowInf_t *inf)
{
    unsigned int regVal = 0;

    // 获取link状态
    regVal = v7_pcieRdReg(V7_GTX_MONITOR + GTX_LINK_UP);
    inf->linkStatus = regVal & 0xF;
    regVal = 0;

    // 获取通道数据流量
    regVal = v7_pcieRdReg(V7_GTX_MONITOR + CH0_DAT_RATE);
    inf->chan0RateKB = regVal;
    regVal = 0;
    regVal = v7_pcieRdReg(V7_GTX_MONITOR + CH1_DAT_RATE);
    inf->chan1RateKB = regVal;
    regVal = 0;

    // 获取通道接收发送数据量
    regVal = v7_pcieRdReg(V7_GTX_MONITOR + CH0_RX_BYTE_NUM);
    inf->chan0TxNumKB = regVal;
    regVal = 0;
    regVal = v7_pcieRdReg(V7_GTX_MONITOR + CH1_RX_BYTE_NUM);
    inf->chan1TxNumKB = regVal;
    regVal = 0;
    regVal = v7_pcieRdReg(V7_GTX_MONITOR + CH0_TX_BYTE_NUM);
    inf->chan0RxNumKB = regVal;
    regVal = 0;
    regVal = v7_pcieRdReg(V7_GTX_MONITOR + CH1_TX_BYTE_NUM);
    inf->chan1RxNumKB = regVal;
}

void showV7LibVersion(void)
{
    printf(" libV7.so VERISON NO:v%s\n", __sf2064_v7_version__);
    printf(" libV7.so BUILD TIME:%s %s\n", __DATE__, __TIME__);
}