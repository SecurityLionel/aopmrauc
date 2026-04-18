#include "dataTrans.h"

// const unsigned int srioAddr[2] = {0x00000000, 0x08000000};
const unsigned int srioAddr = 0x00000000;

#define BUFFER_CNT 16

int ifBandWidthValid(unsigned long timeInterval, unsigned int pkgNum)
{
    long bps, txCnt;

    if (!timeInterval || !pkgNum)
    {
        printf("ERR:    invalid paramters\n");
        return 0;
    }

    txCnt = 1000000000 / (10 * timeInterval);
    bps = txCnt * pkgNum * 256;
    if (bps > MAX_TRANS_SIZE)
    {
        printf("ERR:    beyond max transfer size\n");
        return 0;
    }

    return 1;
}

// @brief: initialize data transfer registers. mode=1, test mode; mode=0 external data source
int initDataXRegs(unsigned int node, unsigned int mode, unsigned short srcId, unsigned short dstId, unsigned long timeInterval, unsigned int pkgNum)
{
    unsigned int rioId, regVal;
    unsigned int startAddr = 0;

    pcieWrReg(DATA_XFER_BASE + NODE_ADDR(node) + TX_SRIO_ADDR * INTERVAL, srioAddr);

    regVal = pcieRdReg(DATA_XFER_BASE + NODE_ADDR(node) + TX_EN * INTERVAL);
    regVal &= 0xFFFFFFFD;

    if (mode == 0)
    {
        // 正常模式，接收对端数据
        regVal |= 0x0;
        pcieWrReg(DATA_XFER_BASE + NODE_ADDR(node) + TX_EN * INTERVAL, regVal);
        printf("INFO:    SET EXTERNAL MODE SUCCESS!!!!\n");
        return 1;
    }
    else if (mode == 1)
    {
        // 测试模式，接收自己模块发送的测试数据
        regVal |= 0x2;
        pcieWrReg(DATA_XFER_BASE + NODE_ADDR(node) + TX_EN * INTERVAL, regVal);
        printf("INFO:    START SET TEST MODE... ...\n");
    }

    // test mode initial
    rioId = ((srcId & 0xff) << 16) | (dstId & 0xff);
    pcieWrReg(DATA_XFER_BASE + NODE_ADDR(node) + TX_ID * INTERVAL, rioId);

    printf("rioId:%x timeInterval:%d-%dms pkgnum:%d-%dKB\n", rioId, timeInterval, timeInterval * 5 / (1000 * 1000), pkgNum, pkgNum * 256 / 1024);

    pcieWrReg(DATA_XFER_BASE + NODE_ADDR(node) + TX_TIME_CNT * INTERVAL, timeInterval);

    pcieWrReg(DATA_XFER_BASE + NODE_ADDR(node) + TX_PKG_NUM, pkgNum);

    regVal = pcieRdReg(DATA_XFER_BASE + NODE_ADDR(node) + TX_ID * INTERVAL);
    //    if(!regVal){
    //        printf("ERR:    set srio id failed:%d\n", regVal);
    //        return 0;
    //    }

    regVal = pcieRdReg(DATA_XFER_BASE + NODE_ADDR(node) + TX_TIME_CNT * INTERVAL);
    if (!regVal)
    {
        printf("ERR:    set TX_TIME_CNT failed:%d\n", regVal);
        return 0;
    }

    printf("after set:    timeInterval:%d-%dms ", regVal, regVal * 5 / (1000 * 1000));

    regVal = 0;
    regVal = pcieRdReg(DATA_XFER_BASE + NODE_ADDR(node) + TX_PKG_NUM * INTERVAL);
    if (!regVal)
    {
        printf("ERR:    set TX_PKG_NUM failed:%d\n", regVal);
        return 0;
    }

    printf("pkgnum:%d-%dKB\nINFO:    SET TEST MODE SUCCESS\n\n", regVal, regVal * 256 / 1024);

    return 1;
}

/* if set success, return buffer size(KB) of each buffer */
int setDataBufferCount(unsigned int chan, unsigned int cnt)
{
    int val = 0;

    val = pcieRdReg(DATA_XFER_BASE + NODE_ADDR(chan) + USR_BUF_NUM * INTERVAL);
    if (val == cnt)
    {
        return val;
    }
    else
    {
        printf("INFO:    CHANNEL:%d    BUFFER_COUNT:%d    DEFAULT_BUFFER_SIZE:0x%08x   SET_BUFFER_SIZE:0x%08x\n", chan, cnt, BUFF_SIZE / val, BUFF_SIZE / cnt);
    }

    pcieWrReg(DATA_XFER_BASE + NODE_ADDR(chan) + USR_BUF_NUM * INTERVAL, cnt);

    return BUFF_SIZE / cnt;
}

unsigned int getBufferSize(unsigned int chan)
{
    int cnt = 0;

    cnt = pcieRdReg(DATA_XFER_BASE + NODE_ADDR(chan) + USR_BUF_NUM * INTERVAL);
    if (cnt == 0)
    {
        return 0;
    }
    else
    {
        return BUFF_SIZE / cnt;
    }
}

void enDataTrans(unsigned int chan, unsigned int en)
{
    int regVal = pcieRdReg(DATA_XFER_BASE + NODE_ADDR(chan) + TX_EN * INTERVAL);

    regVal &= 0xFFFFFFFE;
    regVal |= en;
    pcieWrReg(DATA_XFER_BASE + NODE_ADDR(chan) + TX_EN * INTERVAL, regVal);
}

void getStatusRegVal(unsigned int chan, data_inf_t *data)
{
    data->rate = pcieRdReg(DATA_XFER_BASE + NODE_ADDR(chan) + TX_RATE_CNT * INTERVAL);
    data->rdyCnt = pcieRdReg(DATA_XFER_BASE + NODE_ADDR(chan) + TX_RDY_CNT * INTERVAL);
    data->bufPtr = pcieRdReg(DATA_XFER_BASE + NODE_ADDR(chan) + TX_BUF_POINT * INTERVAL);
    data->cpuRdy = pcieRdReg(DATA_XFER_BASE + NODE_ADDR(chan) + TX_CPU_RDY * INTERVAL);
    data->bufFull = pcieRdReg(DATA_XFER_BASE + NODE_ADDR(chan) + USR_BUF_FCNT * INTERVAL);
}

unsigned int getFpgaDbCount(unsigned int chan)
{
    return pcieRdReg(DATA_XFER_BASE + NODE_ADDR(chan) + DOORBELL_COUNT);
}

unsigned int getDbCount(unsigned int chan)
{
    return pcieRdReg(DATA_XFER_BASE + NODE_ADDR(chan) + PACKET_COUNT);
}

unsigned int getDbVal(unsigned int chan)
{
    return pcieRdReg(DATA_XFER_BASE + NODE_ADDR(chan) + PACKET_ADDR);
}

void finishTxOnePkg(unsigned int chan)
{
    pcieWrReg(DATA_XFER_BASE + NODE_ADDR(chan) + TX_POINT_CUT * INTERVAL, 1);
}

void clearSts(unsigned int chan)
{
    pcieWrReg(DATA_XFER_BASE + NODE_ADDR(chan) + TX_STS_CLR * INTERVAL, 1);
}

unsigned int testFunc(int node)
{
    return pcieRdReg(DATA_XFER_BASE + NODE_ADDR(node) + TEST_REG * INTERVAL);
}
