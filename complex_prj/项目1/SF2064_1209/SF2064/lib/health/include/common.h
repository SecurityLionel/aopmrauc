#ifndef _COMMON_H_
#define _COMMON_H_

#if defined(__cplusplus)
extern "C"
{
#endif

#define _GNU_SOURCE

    /*************************************************** include ****************************************************/

#include <sys/select.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/sysinfo.h>
#include <sys/statvfs.h>
#include <pthread.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>

#include "v7_common.h"

/*************************************************** define ****************************************************/
#define JTBOARD_CNT 4
#define CJBOARD_CNT 2
#define JT_V7_CNT 4
#define CJ_V7_CNT 2

#define MEM_1_MB (1024 * 1024)
#define MEM_1_GB (1024 * 1024 * 1024)

#define LINK_ERR 2
#define LINK_UP 1
#define LINK_DOWN 0

#define JT_BUILD_TIME(x) (0xF10000 + ((x) * 0x10000))
#define JT_VERSION_NO(x) (0xF10001 + ((x) * 0x10000))
#define JT_AURORA_LU(x) (0xF10002 + ((x) * 0x10000))
#define JT_AURORA_CU(x) (0xF10003 + ((x) * 0x10000))
#define JT_TEMPRATURE_REG(x) (0xF10005 + ((x) * 0x10000)) // 温度
#define JT_VCC_1V_REG(x) (0xF10006 + ((x) * 0x10000))     // 1v电压
#define JT_VCC_1P8V_REG(x) (0xF10007 + ((x) * 0x10000))   // 1.8v电压
#define JT_FPGA_DONE_SIG (0xF30004)                       // 解调板内部FPGA done信号

#define CJ_FPGA_DONE_SIG (0xB10000)
    /*************************************************** struct ****************************************************/

#pragma pack(4)

    /**************************** CPU板 ***********************/
    // 内存使用情况
    struct disk_usage_t
    {
        double total_gb;
        double used_gb;
        double available_gb;
    };

    // cpu板和采集板建链情况
    struct cjLinkStatus_t
    {
        unsigned char chanID[CJBOARD_CNT];
        char chanxLink[CJBOARD_CNT];
    };

    // cpu板和解调板建链情况
    struct jtLinkStatus_t
    {
        unsigned char chanID[JTBOARD_CNT];
        char chanxLink[JTBOARD_CNT];
    };

    // cpu板做主扫链后, 采集板内部1800端口状态
    struct cj1800Status_t
    {
        char z7Link;             // 1800和z7建链状态
        char v7xLink[CJ_V7_CNT]; // 1800和V7建链状态
    };

    struct cpuHealthInf_t
    {
        float temp;
        float usage;
        double k7Temp;

        struct disk_usage_t cpuMem;
        struct disk_usage_t exDisk;
        struct jtLinkStatus_t jtLinkSta;
        struct cjLinkStatus_t cjLinkSta;
        struct cj1800Status_t cj1800Sta[CJBOARD_CNT];
    };

    typedef union
    {
        struct
        {
            unsigned int sec : 6;
            unsigned int min : 6;
            unsigned int hour : 5;
            unsigned int year : 6;
            unsigned int mon : 4;
            unsigned int day : 5;
        } btime_t;

        unsigned int btime;
    } Time_t;

    /**************************** RTM板 ***********************/
    struct rtmHealthInf_t
    {
        double temp;
        struct rtmFlowInf_t rtmFlowInf;
    };

    /**************************** 解调板 ***********************/
    // 解调板编译时间和版本号. 编译时间格式: DDDDD-MMMM-YYYYYY-hhhhh-mmmmmm-ssssss
    struct boardVerInf_t
    {
        Time_t buildTime;
        unsigned long versionNo;
    };

    // 解调板的遥测信息
    struct jtBitInf_t
    {
        unsigned char fpgaDoneSig; // f1/f2/f3/f4加载状态
        unsigned char alu;         // AuroraLaneUp
        unsigned char acu;         // AuroraChannelUp
        double temp;               // 温度 - 原始数据 * 503.975 / 65536.0 - 273.15;
        double vcc;                // 1v 电压 - 原始数据 * 3.0 / 65536.0;
        double vcc1p8;             // 1.8v 电压 - 原始数据 * 3.0 / 65536.0;
    };

    struct jtSigleBoard_t
    {
        struct boardVerInf_t verInf[JT_V7_CNT];
        struct jtBitInf_t bitInf[JT_V7_CNT];
    };

    /**************************** 采集板 ***********************/
    struct cjBitInf_t
    {
        unsigned char f1AuroraChannelup;     // V7和解调板f1 Aurora接口channel up标志
        unsigned char f2AuroraChannelup;     // V7和解调板f2 Aurora接口channel up标志
        unsigned char f3AuroraChannelup;     // V7和解调板f3 Aurora接口channel up标志
        unsigned char f4AuroraChannelup;     // V7和解调板f4 Aurora接口channel up标志
        unsigned char z7AuroraChannelup;     // V7至Z7 Aurora接口channel up标志
        unsigned char v7SrioLinkInitialized; // V7至SRIO link_Initialized状态
        unsigned char jzMMCMLOCK;            // V7至SRIO link_Initialized状态
        unsigned char adMMCMLOCK;            // AD时钟MMCMLOCK标志
        unsigned char adc_1Link;             // ADC_1建链标志
        unsigned char adc_2Link;             // ADC_2建链标志
        unsigned char adc_1RxEn;             // ADC_1接收使能有效标志
        unsigned char adc_2RxEn;             // ADC_1接收使能有效标志
        unsigned char ddr_c0Link;            // DDR C0建链标志
        unsigned char ddr_c1Link;            // DDR C1建链标志
        unsigned char v7DoneSig;             // V7A/V7B加载状态
        double temp;                         // 温度 - 原始数据 * 503.975 / 65536.0 - 273.15;
        double vcc;                          // 1v 电压 - 原始数据 * 3.0 / 65536.0;
        double vcc1p8;                       // 1.8v 电压 - 原始数据 * 3.0 / 65536.0;
    };

    struct cjSigleBoard_t
    {
        struct boardVerInf_t verInf[CJ_V7_CNT];
        struct cjBitInf_t bitInf[CJ_V7_CNT];
    };

    // 以上所有模块汇总
    typedef struct
    {
        struct cpuHealthInf_t cpuHealth;
        struct rtmHealthInf_t rtmHealth;
        struct jtSigleBoard_t jtHealth[JTBOARD_CNT];
        struct cjSigleBoard_t cjHealth[CJBOARD_CNT];
    } bothHealthRecord_t;

#if defined(__cplusplus)
}
#endif

#endif
