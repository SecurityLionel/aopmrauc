#ifndef _TIMESERVICE_H_
#define _TIMESERVICE_H_

#if defined(__cplusplus)
extern "C" 
{
#endif

#include "v7_common.h"

typedef struct {
    char  year;   // 年（00-99）
    char  mon;
    char  day;    // 年积日（1-366）
    char  hour;    // 时（0-23）
    char  min; // 分（0-59）
    char  sec; // 秒（0-59）
}BTIME;

#if 0
char pulse2Symbol(int widthMs);
unsigned char parseBCD(unsigned char bcd);
BTIME *decodeBcode(unsigned char *buffer);
void *getBCodeFromFpga(void);
#endif

void getDateFromRtm(BTIME *buf);

#if defined(__cplusplus)
}
#endif

#endif
