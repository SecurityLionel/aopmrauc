#ifndef _V7_API_H_
#define _V7_API_H_

#if defined(__cplusplus)
extern "C"
{
#endif

#include "v7_common.h"

    unsigned int initV7(void);
    void destroyV7Fd(void);
    int v7_pcieRdReg(unsigned int offset);
    void v7_pcieWrReg(unsigned int offset, unsigned int val);
    void waitMsiIntr(void);
    int switchClockType(unsigned char sw);
    int waitV7MsiIntr(void);
    void manulMsi();
    int getMsiRegVal(unsigned int offset);
    void getV7Version(void);
    int setV7Msi(char sel, unsigned short irqVector, char en);
    void getMsiConf();
    unsigned int getLockStatus(void);
    char getV7Temp(double *temprature);
    void clearRtmChannelRate(void);
    void getRtmChannelStatus(struct rtmFlowInf_t *inf);

#if defined(__cplusplus)
}
#endif

#endif
