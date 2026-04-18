#ifndef __P2S_FUNC_H__
#define __P2S_FUNC_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "rio-common.h"

#define DEV_PATH "/dev/pcie2srio_driver"

#define GET_PHY_ADDR 0xA001
#define SET_FPGA_VAL 0xA002
#define GET_FPGA_VAL 0xA003
#define INIT_INBOUND 0xA004
#define GET_MSI_COUNT 0xA005
#define WAIT_DOORBELL 0xA006
#define GET_NODE_ADDR 0xA007

#define RESREVE_SIZE_1MB (1024 * 1024)

#define ERROR (0)
#define OK (1)

#define NODE_NUM 8
#define CHAN_NUM 8
#define KERNEL_MEM_NUM  64

#define OUTB_NUM 6
#define CHIP_NUM 32
#define RES_SIZE 64

    struct ly_p2s_inf
    {
        unsigned int offset;
        unsigned int val;
    };

    struct p2s_inb_t
    {
        unsigned long long phyAddr;
        void *virtAddr;
    };

    unsigned int initP2s(void);
#if 0
void initChannel(void);
#else
    void initChannel(unsigned short channel, unsigned short id);
#endif

    void destroyFd(void);
    unsigned int getInbAddr(int index);
    // void *getInbVirtAddr(int index);
    long getInbVirtAddr(int index);

    unsigned int pcieRdReg(unsigned int offset);
    void pcieWrReg(unsigned int offset, unsigned int val);
    int p2sRioInboundInit(int index);
    int mapInb2Srio(int index, unsigned char modouleId);
    unsigned int waitDoorBell(void);
    int srcId2Channel(int srcid);

    int mw(int channel, int destId, int hop, unsigned int offset, unsigned int val);
    int mr(int channel, int destId, int hop, unsigned int offset, unsigned int *pVal);

    void SetRioDmaMode(void);
    int Vx7_0_RioMasterConfig(unsigned short frameId, unsigned short minId, unsigned short maxId);
    int Vx7_0_RioInitialize(void *dbHook, void *msgHook, void *dataHook, void *eventHook);
    int Vx7_0_RioWriteDataL(unsigned short srcId, unsigned short logicId, const int offset, const char *pData, const int size);
    int Vx7_0_RioReadDataL(unsigned short srcId, unsigned short logicId, const int offset, char *pBuf, const int size);
    int Vx7_0_RioSetLogicId(int channel, unsigned short logicId);
    int RioSendDoorbellL(unsigned short channel, unsigned short logicId, unsigned short data);
    int RioInitialize();
    int p2s_pcieRequstIdSet(int bdf);
    void srioInit(unsigned short channel);
    void rioInboundInit(void);
    void printInbData(int len);
    int rioMr(int channel, unsigned short dstid, int hop, int reg);
    int showFpgaRioIpReg(unsigned short channel);
    unsigned int initFpgaInbRegs(unsigned int moduleNum, unsigned char *chanId);
    int clearInboundRegs(int index);

    void getMsiCount(struct ly_p2s_inf *p2s);
    char getK7Temp(double *temprature);

    void showInbound(void);

    /* @name: boardInitialize
     * @mode: 0 - test mode; 1 - regular mode(external data source)
     * @cjBufCnt: cj board. buffer count
     * @jtBufCnt: jt board. buffer count
     * @flag:     0 - dont init ibound; 1 - init inbound
     */
    void boardInitialize(int mode, int cjBufCnt, int jtBufCnt, unsigned char flag);

    long getNodeVirtAddr(int index);

#define DELTA (0x4)
#define PINTERVAL (0x10000)
#define PCIE_BASE_ADDR (0x20000)

/* maintant packet base addr */
#define RIO_MAINT_OFFSET (0x40000)

#define MAINT_WR_REG(index, reg, regv) pcieWrReg((RIO_MAINT_OFFSET + (reg * DELTA) + (index * PINTERVAL)), (regv))
#define MAINT_RD_REG(index, reg, regv) regv = pcieRdReg((RIO_MAINT_OFFSET + (reg * DELTA) + (index * PINTERVAL)))

/* P2S base addr */
#define RIO_P2S_OFFSET (0x30000)
#define P2S_WR_REG(reg, regv) pcieWrReg((RIO_P2S_OFFSET + (reg * DELTA)), (regv))
#define P2S_RD_REG(reg, regv) regv = pcieRdReg((RIO_P2S_OFFSET + (reg * DELTA)))

    // #define MSI_FIFO_DOUT     (0x10 * DELTA)    // MSI INFO¿¿¿¿¿¿¿¿MSI¿¿¿¿¿
    // #define MSI_FIFO_COUNT    (0x11 * DELTA)    // MSI INFO¿¿

#define MSI_FIFO_DOUT (0x38 * DELTA)  //
#define MSI_FIFO_COUNT (0x34 * DELTA) //

#define CHAN_ADDR(x) ((x) * 0x100)

#ifdef __cplusplus
}
#endif

#endif
