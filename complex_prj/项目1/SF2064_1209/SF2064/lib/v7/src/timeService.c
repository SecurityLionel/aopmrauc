#include "timeService.h"

void getDateFromRtm(BTIME *buf)
{
    unsigned char flag;
    flag = v7_pcieRdReg(0x20000+0x30);
//    printf("time flag:%d\n", flag);
    if(flag == 0){
        v7_pcieWrReg(0x20000+0x8, 0x1);

        buf->year = v7_pcieRdReg(0x20000+0x10) - 2000;
        buf->mon  = v7_pcieRdReg(0x20000+0x14) & 0xff;
        buf->day  = v7_pcieRdReg(0x20000+0x18) & 0xff;
        buf->hour = v7_pcieRdReg(0x20000+0x1c) & 0xff;
        buf->min  = v7_pcieRdReg(0x20000+0x20) & 0xff;
        buf->sec  = v7_pcieRdReg(0x20000+0x24) & 0xff;
    }
}

#if 0
// 脉冲宽度转码元类型（0/1/P）
char pulse2Symbol(int widthMs)
{
    if (widthMs >= 7 && widthMs <= 9) return 'P'; // P码（8ms±1ms容差）
    else if (widthMs >= 4 && widthMs <= 6) return '1'; // 1码（5ms）
    else if (widthMs >= 1 && widthMs <= 3) return '0'; // 0码（2ms）
    else return 'E'; // 错误
}

unsigned char parseBCD(unsigned char bcd)
{
    return ((bcd >> 4) * 10) + (bcd & 0x0f);
}

BTIME *decodeBcode(unsigned char *buffer, int len)
{
    BTIME result;
    int pos = 0;

    // 1. 检测帧头（两个连续的P码）
    while (pos < len - 1) {
        if (pulse2Symbol(buffer[pos]) == 'P' && 
            pulse2Symbol(buffer[pos+1]) == 'P') {
            pos += 2; // 跳过Pr码
            break;
        }
        pos++;
    }
    
    // 2. 提取码元（跳过P0-P9）
    int bit_idx = 0;
    for (; pos < len && bit_idx < 100; pos++) {
        char sym = pulse2Symbol(buffer[pos]);
        if (sym == 'P') continue; // 跳过位置标识符
        if (sym == 'E') return -1; // 错误

        // buffer[bit_idx++] = (sym == '1') ? 1 : 0;
    }

    // 3. 解析时间字段（示例仅解析基础字段）
    // 秒（码元3-9，7位BCD）
    uint8_t sec_bcd = 0;
    for (int i=2; i<=8; i++) sec_bcd = (sec_bcd << 1) | buffer[i];
    result->second = parseBCD(sec_bcd);

    // 分（码元10-16）
    uint8_t min_bcd = 0;
    for (int i=9; i<=15; i++) min_bcd = (min_bcd << 1) | buffer[i];
    result->minute = parseBCD(min_bcd);

    // 时（码元17-23）
    uint8_t hour_bcd = 0;
    for (int i=16; i<=22; i++) hour_bcd = (hour_bcd << 1) | buffer[i];
    result->hour = parseBCD(hour_bcd);

    // 天（码元24-33，10位BCD）
    uint16_t day_bcd = 0;
    for (int i=23; i<=32; i++) day_bcd = (day_bcd << 1) | buffer[i];
    result->day = parseBCD(day_bcd >> 8) * 100 + parseBCD(day_bcd & 0xFF);

    return &result;
}

/* @函数说明: 从FPGA的FIFO中取出B码 */
void *getBCodeFromFpga(void)
{
    int i, len = 0;
    unsigned char bCode[0x100000];

    do{
        waitV7MsiIntr();
        len = 0;

        for(i = 0; i < len; i++){
            bCode[i] = v7_pcieRdReg(FPGA_BCODE_FIFO);
        }

        /* 通过消息队列发给其它任务 */

    }while(1);
}
void *getBCodeFromFpga(void)
{
    int i, len = 0;
    unsigned char bCode[0x100000];

    do{

        bCode[i] = v7_pcieRdReg(FPGA_BCODE_FIFO);

        /* 通过消息队列发给其它任务 */

    }while(1);
}
#endif
