#ifndef _HEALTH_H_
#define _HEALTH_H_

#if defined(__cplusplus)
extern "C"
{
#endif

#include "common.h"

#define EXT_DISK_PATH "/home/user/local_1t"
#define RECORD_PATH "/home/user/local_1t/record"
#define TEMP_FILE "/sys/class/thermal/thermal_zone0/temp"
#define CHECK_INTERVAL 300 // 5分钟 = 300秒
#define MONTH_IN_YEAR 12
#define OVER_DAY 29

// CPU板健康管理信息
float get_cpu_temperature();
float get_cpu_usage();
void get_memory_usage(unsigned long *total, unsigned long *used);
void get_disk_usage(struct disk_usage_t *diskInf);
void getExBoardLinkStatus(struct jtLinkStatus_t *jtLink, struct cjLinkStatus_t *cjLink); // RTM板健康管理和链路监控信息
void getCjSw1800LinkStatus(struct cpuHealthInf_t *cpu);
void getCpuBoardHealthInf(struct cpuHealthInf_t *cpu);
// RTM板健康管理信息
void getRtmBoardHealthInf(struct rtmHealthInf_t *rtm);
// 采集板健康管理信息
void getCjBitInf(struct cjSigleBoard_t *cjInf, const struct cjLinkStatus_t cjLink, const struct cj1800Status_t cj1800Link, const int index);
// 解调板健康管理信息
void getJtBitInf(struct jtSigleBoard_t *jtInf, const struct jtLinkStatus_t jtLink, const int index);
// CPU板/RTM板/解调板/采集板健康管理信息汇总
void gatherDeviceHealthInf(bothHealthRecord_t *data);

// 函数声明
void *recordingHealthInfThread(void *para);
void gatherDeviceHealthRecord(bothHealthRecord_t *record);
int createDailyFolder(void);
void cleanupOldFolders(void);
int isLeapYear(int year);
int getDaysInMonth(int year, int month);
void getCurrentDatetime(char *date_str, char *time_str);
void updateDailyFolderName(void);
void showHealthInf(const bothHealthRecord_t *data);
void recordHealthInf(const bothHealthRecord_t *data, FILE *file);

#if defined(__cplusplus)
}
#endif

#endif

