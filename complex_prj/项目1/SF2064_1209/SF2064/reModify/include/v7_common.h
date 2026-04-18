#ifndef _V7_COMMON_H_
#define _V7_COMMON_H_

#if defined(__cplusplus)
extern "C"
{
#endif

    /*************************************************** include ****************************************************/

#include <fcntl.h>
#include <pthread.h>
#include <semaphore.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/select.h>
#include <sys/time.h>
#include <termios.h>
#include <unistd.h>

    /*************************************************** define ****************************************************/

#define OK (1)
#define ERROR (0)

#define V7_PATH "/dev/ly_v7_driver"

#define GET_PHY_ADDR 0xA001
#define SET_FPGA_VAL 0xA002
#define GET_FPGA_VAL 0xA003
#define WAIT_MSI_INTR 0xA004

#define V7_SYS_TOP_BASE 0x00000
#define V7_FPGA_VERSION 0x08
#define V7_COMPILE_YEAR_H 0x80 /* 编译时间年寄存器[15:8] */
#define V7_COMPILE_YEAR_L 0x84 /* 编译时间年寄存器[7:0] */
#define V7_COMPILE_MONTH 0x88  /* 编译时间月寄存器 */
#define V7_COMPILE_DAY 0x8C    /* 编译时间日寄存器 */
#define V7_COMPILE_HOUR 0x90   /* 编译时间时寄存器 */
#define V7_COMPILE_MINU 0x94   /* 编译时间分寄存器 */
#define V7_COMPILE_SEC 0x98    /* 编译时间秒寄存器 */
#define LOCK_STATUS 0xC0
#define CLOCK_SWITCH 0xC4

#define V7_MSI_MODULE 0x30000
#define TEST_REG 0x04   /* 测试寄存器，只读, 32位 */
#define MSI_EN 0x08     /* MSI使能, 最低为写1使能 */
#define MSI_SEL 0x0C    /* MSI选择, 0：外部PPS脉冲中断；1：内部手动写中断 */
#define MSI_MUAL 0x10   /* 手动触发中断，用于测试 */
#define MSI_VECTOR 0x14 /* 中断向量号 */
#define MSI_CLR 0x18    /* MSI中断计数清零 */
#define MSI_CNT 0x1C    /* MSI中断计数 */

// GTX信息监控模块
#define V7_GTX_MONITOR 0x50000
#define GTX_TEST_REG 0x00 // 测试寄存器: 32位默认值0x15152323
#define TEST_DEFAULT_VAL 0x15152323
#define GTX_LINK_UP 0x04     /* GTX的link状态:   BIT0:与采集板连接的第一路X4； \
                                                BIT1:与采集板连接的第二路X4；     \
                                                BIT2:与存储板连接的第一路X4；     \
                                                BIT3:与存储板连接的第二路X4 */
#define CH0_DAT_RATE 0x8     // 通道0数据流量
#define CH1_DAT_RATE 0xC     // 通道1数据流量
#define CH0_RX_BYTE_NUM 0x10 // 通道0接收数据量
#define CH1_RX_BYTE_NUM 0x14 // 通道1接收数据量
#define CH0_TX_BYTE_NUM 0x18 // 通道0发送数据量
#define CH1_TX_BYTE_NUM 0x1C // 通道1发送数据量
#define CHx_RATE_CLEAR 0x20  // 流量清零

    /*************************************************** typedef ****************************************************/
    struct ly_v7_inf
    {
        unsigned int offset;
        unsigned int val;
    };

    struct rtmFlowInf_t
    {
        unsigned int linkStatus;
        unsigned int chan0RateKB;
        unsigned int chan1RateKB;
        unsigned int chan0TxNumKB;
        unsigned int chan1TxNumKB;
        unsigned int chan0RxNumKB;
        unsigned int chan1RxNumKB;
    };

#if defined(__cplusplus)
}
#endif

#endif
