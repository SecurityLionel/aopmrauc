#ifndef _DATA_TRANS_H_
#define _DATA_TRANS_H_

#if defined(__cplusplus)
extern "C"
{
#endif

#include "rio-common.h"

    extern unsigned int pcieRdReg(unsigned int offset);
    extern void pcieWrReg(unsigned int offset, unsigned int val);

#define DATA_XFER_BASE 0xC0000

#define TEST_REG 0x00
#define TX_EN 0x04
#define TX_ID 0x08       // bit31~16 srcID    bit15~0 dstID
#define TX_TIME_CNT 0x0C // time interval unit: 5ns
#define TX_PKG_NUM 0x10  // how many packets are sent in one frame of data, each packet 256Byte
#define TX_RATE_CNT 0x14 // current traffic, refresh every 1s
#define TX_RDY_CNT 0x18  // send backpressure count register
#define TX_BUF_POINT 0x1C
#define TX_POINT_CUT 0x20 // how many buffers have vaild data
#define TX_STS_CLR 0x24   // w1c, clear status regs
#define TX_CPU_RDY 0x28   // CPU backpressure count register
#define TX_SRIO_ADDR 0x30 //
#define PACKET_COUNT 0x34
#define PACKET_ADDR 0x38    // bit31-24:srcId, bit23-16:dstId, bit15-0:dbval
#define USR_BUF_NUM 0x40    // user buffer number
#define USR_BUF_FCNT 0x44   // user buffer full counter
#define DOORBELL_COUNT 0x50 // doorbell count per sec

#define NODE_ADDR(x) ((x) * 0x100)

#define MAX_TRANS_SIZE 1717986918 // max trans size 1.6GB
#define BUFFER_NUMS 4
#define INTERVAL 1

#define SRIO_MODULE_NUM 8
#define BUFF_SIZE (64 * 1024 * 1024) // 256MB
#define MAX_INDEX 8
#define MAX_USRBUF_SIZE (16 * 1024 * 1024)

    typedef struct
    {
        unsigned int rate;
        unsigned int rdyCnt;
        unsigned int bufPtr;
        unsigned int cpuRdy;
        unsigned int bufFull;
    } data_inf_t;

    void enDataTrans(unsigned int chan, unsigned int en);
    int initDataXRegs(unsigned int node, unsigned int mode, unsigned short srcId, unsigned short dstId, unsigned long timeInterval, unsigned int pkgNum);
    void getStatusRegVal(unsigned int chan, data_inf_t *data);
    int setDataBufferCount(unsigned int chan, unsigned int cnt);
    void finishTxOnePkg(unsigned int chan);
    void clearSts(unsigned int chan);
    unsigned int getFpgaDbCount(unsigned int chan);
    unsigned int getDbCount(unsigned int chan);
    unsigned int getDbVal(unsigned int chan);
    void *getRdAddr(unsigned int dbval, unsigned int usrBufSize);
    unsigned int testFunc(int node);
    unsigned int getBufferSize(unsigned int chan);

#if defined(__cplusplus)
}
#endif

#endif
