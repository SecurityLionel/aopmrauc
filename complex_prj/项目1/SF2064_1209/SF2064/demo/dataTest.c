#include "dataTrans.h"
#include "p2sDevInfo.h"
#include "p2sFunc.h"

void main(void)
{
    unsigned int size;
    unsigned int chan, cnt;

    for (chan = 0; chan < 7; chan++)
    {
        size = getBufferSize(chan);
        cnt = pcieRdReg(DATA_XFER_BASE + NODE_ADDR(chan) + USR_BUF_NUM * INTERVAL);
        printf("chan:%d size:%x cnt:%d\n", chan, size, cnt);
    }
}