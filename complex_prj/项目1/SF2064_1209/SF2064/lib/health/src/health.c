#include "health.h"
#include "p2sFunc.h"
#include "swiApi.h"
#include "v7Api.h"
#include "p2sDevInfo.h"

// 版本号
const char *__sf2064_health_version__ = "1.1";

/*************************************************** CPU板 ********************************************************************/
void showHealthLibBVersion(void)
{
    printf(" libHealth.so VERISON NO:v%s\n", __sf2064_health_version__);
    printf(" libHealth.so BUILD TIME:%s %s\n\n", __DATE__, __TIME__);
}

void showVersion(void)
{
    printf("[软件版本信息]\n");
    showP2SLibVersion();
    showV7LibVersion();
    showHealthLibBVersion();
}

// 获取CPU温度（摄氏度）
float get_cpu_temperature()
{
    FILE *thermal_file = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
    if (!thermal_file)
        return -1;

    int millicelsius;
    if (fscanf(thermal_file, "%d", &millicelsius) != 1)
    {
        fclose(thermal_file);
        return -1;
    }
    fclose(thermal_file);
    return millicelsius / 1000.0;
}

// 获取CPU占用率（百分比）
float get_cpu_usage()
{
    FILE *stat_file = fopen("/proc/stat", "r");
    if (!stat_file)
        return -1;

    char cpu_label[16];
    unsigned long user, nice, system, idle, iowait, irq, softirq;
    if (fscanf(stat_file, "%s %lu %lu %lu %lu %lu %lu %lu",
               cpu_label, &user, &nice, &system, &idle, &iowait, &irq, &softirq) != 8)
    {
        fclose(stat_file);
        return -1;
    }
    fclose(stat_file);

    unsigned long total_idle = idle + iowait;
    unsigned long total_nonidle = user + nice + system + irq + softirq;
    unsigned long total = total_idle + total_nonidle;

    // 等待0.5秒后再次采样
    usleep(500000);
    stat_file = fopen("/proc/stat", "r");
    if (!stat_file)
        return -1;

    if (fscanf(stat_file, "%s %lu %lu %lu %lu %lu %lu %lu",
               cpu_label, &user, &nice, &system, &idle, &iowait, &irq, &softirq) != 8)
    {
        fclose(stat_file);
        return -1;
    }
    fclose(stat_file);

    unsigned long new_total_idle = idle + iowait;
    unsigned long new_total_nonidle = user + nice + system + irq + softirq;
    unsigned long new_total = new_total_idle + new_total_nonidle;

    // 计算差值
    unsigned long total_diff = new_total - total;
    unsigned long idle_diff = new_total_idle - total_idle;

    return (total_diff > 0) ? (100.0 * (total_diff - idle_diff) / total_diff) : 0;
}

// 获取内存使用情况（单位：KB）
void get_memory_usage(unsigned long *total, unsigned long *used)
{
    struct sysinfo sys_info;
    if (sysinfo(&sys_info) != 0)
    {
        *total = *used = 0;
        return;
    }

    *total = sys_info.totalram * sys_info.mem_unit;
    unsigned long free_mem = sys_info.freeram * sys_info.mem_unit;
    *used = *total - free_mem;
}

#define MNT_CNT 2

typedef struct
{
    unsigned long long total_size;
    unsigned long long free_size;
    unsigned long long available_size;
    unsigned long long used_size;
} DISKUSAGE_T;

void single_node_usage(const char *path, struct statvfs buf, DISKUSAGE_T *ret)
{
    if (statvfs(path, &buf) != 0)
    {
        perror("statvfs");
        exit(EXIT_FAILURE);
    }

    // 计算块大小和总块数
    unsigned long long block_size = buf.f_frsize;
    unsigned long long total_blocks = buf.f_blocks;
    unsigned long long free_blocks = buf.f_bfree;
    unsigned long long available_blocks = buf.f_bavail;

    // 计算容量（字节为单位）
    ret->total_size = total_blocks * block_size;
    ret->free_size = free_blocks * block_size;
    ret->available_size = available_blocks * block_size;
    ret->used_size = ret->total_size - ret->free_size;
}

void get_disk_usage(struct disk_usage_t *diskInf)
{
    int i = 0;
    DISKUSAGE_T res[MNT_CNT];
    const char *path[] = {"/", EXT_DISK_PATH};
    struct statvfs buf[MNT_CNT];

    for (; i < MNT_CNT; i++)
    {
        single_node_usage(path[i], buf[i], &res[i]);
    }

    // 转换为GB（可选：根据需求调整单位）
    diskInf->total_gb = ((double)res[0].total_size + (double)res[1].total_size) / MEM_1_GB;
    diskInf->used_gb = ((double)res[0].used_size + (double)res[1].used_size) / MEM_1_GB;
    diskInf->available_gb = ((double)res[0].available_size + (double)res[1].available_size) / MEM_1_GB;
}

unsigned short cpuBitCheck(void)
{
    /* 低8位有效: bit7 - unused; bit6 - 分机槽位6解调板, bit3 - 分机槽位3解调板, bit2 - 分机槽位2解调板
                 bit1 - 分机槽位1解调板, bit0 - 分机槽位0解调板, bit5 - 分机槽位5采集板, bit4 - 分机槽位4采集板
    */
    unsigned short bitMask = 0;
    unsigned char i = 0;
    unsigned int val = 0xff;

    for (; i < CHAN_NUM; i++)
    {
        if (mr(i, 0xff, 0, 0x60, &val) != 0)
        {
            val &= 0xff;
            if (val == i)
            {
                bitMask |= (1 << val);
            }
        }
    }

    return bitMask;
}

void getExBoardLinkStatus(struct jtLinkStatus_t *jtLink, struct cjLinkStatus_t *cjLink)
{
    unsigned short i, index = 0;
    int val, link;
    
    for (i = 0; i < CHAN_NUM - 1; i++)
    {
        index = i;

        MAINT_RD_REG(index, 0x22, val);
        link = ((val >> 8) & 0x3);

        // 采集板link 状态
        if (index == 4 || index == 5)
        {
            cjLink->chanID[index % 4] = i;
    
            if (link == 3)
            {
                cjLink->chanxLink[index % 4] = LINK_UP;
    
            }
            else
            {
                cjLink->chanxLink[index % 4] = LINK_DOWN;
    
            }
        }
        else
        {
            // 解调板link 状态
            if (i == 6)
            {
                continue;
            }

            jtLink->chanID[index] = i;
            if (link == 3)
            {
                jtLink->chanxLink[index] = LINK_UP;
    
            }
            else
            {
                jtLink->chanxLink[index] = LINK_DOWN;
    
            }
        }
    }
}

const char cjChannel[CJBOARD_CNT] = {4, 5};
void getCjSw1800LinkStatus(struct cpuHealthInf_t *cpu)
{
    int reg158, ret;
    int i = 0;

    if (cpu == NULL)
    {
        printf("[ERR %s %d]    INVALID struct cpuHealthInf_t\n", __FUNCTION__, __LINE__);
        return;
    }

    for (; i < CJBOARD_CNT; i++)
    {
        // 确认CPU板到采集板是否建链
        if (cpu->cjLinkSta.chanxLink[i] == LINK_UP)
        {
            ret = rioSwiPortStatus(cjChannel[i], 0xff, 1, 0, 1, &reg158);
            if (ret != -1)
            {
                cpu->cj1800Sta[i].z7Link = ret - 1;
            }
            ret = rioSwiPortStatus(cjChannel[i], 0xff, 1, 12, 1, &reg158);
            if (ret != -1)
            {
                cpu->cj1800Sta[i].v7xLink[0] = ret - 1;
            }
            ret = rioSwiPortStatus(cjChannel[i], 0xff, 1, 16, 1, &reg158);
            if (ret != -1)
            {
                cpu->cj1800Sta[i].v7xLink[1] = ret - 1;
            }
            continue;
        }

        cpu->cj1800Sta[i].z7Link = LINK_DOWN;
        cpu->cj1800Sta[i].v7xLink[0] = LINK_DOWN;
        cpu->cj1800Sta[i].v7xLink[1] = LINK_DOWN;
    }
}

void getCpuBoardHealthInf(struct cpuHealthInf_t *cpu)
{
    unsigned long total, used;

    // CPU温度
    cpu->temp = get_cpu_temperature();
    
    // CPU占用率
    cpu->usage = get_cpu_usage();

    // CPU内存使用情况
    get_memory_usage(&total, &used);
    cpu->cpuMem.total_gb = (total * 1.0) / MEM_1_GB;
    cpu->cpuMem.used_gb = (used * 1.0) / MEM_1_GB;
    cpu->cpuMem.available_gb = ((total - used) * 1.0) / MEM_1_GB;
    
    // CPU磁盘使用情况
    get_disk_usage(&cpu->exDisk);
    
    // CPU和采集板/解调板
    getExBoardLinkStatus(&(cpu->jtLinkSta), &(cpu->cjLinkSta));
    
    // 采集板内部1800状态
    getCjSw1800LinkStatus(cpu);
    
    // k7温度
    getK7Temp(&(cpu->k7Temp));
}

void getRtmBoardHealthInf(struct rtmHealthInf_t *rtm)
{
    getV7Temp(&(rtm->temp));
    getRtmChannelStatus(&(rtm->rtmFlowInf));
}

// 获取单个解调板内部4片v7的bit信息
void getJtBitInf(struct jtSigleBoard_t *jtInf, const struct jtLinkStatus_t jtLink, const int index)
{
    int i = 0;
    unsigned short channel, rioid;
    unsigned long temp;
    unsigned long vcc1;
    unsigned long vcc1p8;
    unsigned long doneSig;

    if (jtLink.chanxLink[index] == LINK_UP)
    {
        channel = jtLink.chanID[index];

        rioid = getRioidL(channel, 0xC); // 根据逻辑ID查找物理ID
        if (rioid)                       // 节点存在
        {
            Vx7_0_RioReadDataL(channel, 0xC, JT_FPGA_DONE_SIG * 8, (char *)&doneSig, 8);
            for (i = 0; i < JT_V7_CNT; i++)
            {
                Vx7_0_RioReadDataL(channel, 0xC, JT_BUILD_TIME(i) * 8, (char *)&(jtInf->verInf[i].buildTime.btime), 8);
                //                printf("[DBG %s %d] REG:%08x VAL:%08x\n", __FUNCTION__, __LINE__, JT_BUILD_TIME(i) * 8, jtInf->verInf[i].buildTime.btime);
                Vx7_0_RioReadDataL(channel, 0xC, JT_VERSION_NO(i) * 8, (char *)&(jtInf->verInf[i].versionNo), 8);
                //                printf("[DBG %s %d] REG:%08x VAL:%08x\n", __FUNCTION__, __LINE__, JT_BUILD_TIME(i) * 8, jtInf->verInf[i].versionNo);
                Vx7_0_RioReadDataL(channel, 0xC, JT_AURORA_LU(i) * 8, (char *)&(jtInf->bitInf[i].alu), 8);
                //                printf("[DBG %s %d] REG:%08x VAL:%08x\n", __FUNCTION__, __LINE__, JT_BUILD_TIME(i) * 8, jtInf->bitInf[i].alu);
                Vx7_0_RioReadDataL(channel, 0xC, JT_AURORA_CU(i) * 8, (char *)&(jtInf->bitInf[i].acu), 8);
                //                printf("[DBG %s %d] REG:%08x VAL:%08x\n", __FUNCTION__, __LINE__, JT_BUILD_TIME(i) * 8, jtInf->bitInf[i].acu);

                Vx7_0_RioReadDataL(channel, 0xC, JT_TEMPRATURE_REG(i) * 8, (char *)&temp, 8);
                //                printf("[DBG %s %d] REG:%08x VAL:%08x\n", __FUNCTION__, __LINE__, JT_BUILD_TIME(i) * 8, temp);
                jtInf->bitInf[i].temp = temp * 503.975 / 65536.0 - 273.15;

                Vx7_0_RioReadDataL(channel, 0xC, JT_VCC_1V_REG(i) * 8, (char *)&vcc1, 8);
                //                printf("[DBG %s %d] REG:%08x VAL:%08x\n", __FUNCTION__, __LINE__, JT_BUILD_TIME(i) * 8, vcc1);
                jtInf->bitInf[i].vcc = vcc1 * 3.0 / 65536.0;

                Vx7_0_RioReadDataL(channel, 0xC, JT_VCC_1P8V_REG(i) * 8, (char *)&vcc1p8, 8);
                //                printf("[DBG %s %d] REG:%08x VAL:%08x\n", __FUNCTION__, __LINE__, JT_BUILD_TIME(i) * 8, vcc1p8);
                jtInf->bitInf[i].vcc1p8 = vcc1p8 * 3.0 / 65536.0;

                if (doneSig & (0x1 << i))
                {
                    jtInf->bitInf[i].fpgaDoneSig = 1;
                }
                else
                {
                    jtInf->bitInf[i].fpgaDoneSig = 0;
                }
            }
        }
    }
}

static char v7Name[CJ_V7_CNT][8] = {"V7A", "V7B"};
// 获取单个采集板内部2片v7的bit信息
void getCjBitInf(struct cjSigleBoard_t *cjInf, const struct cjLinkStatus_t cjLink, const struct cj1800Status_t cj1800Link, const int index)
{
    int i = 0;
    unsigned short channel, rioid;
    unsigned long done;

    unsigned long long v7BitCheck;
    unsigned long long v7Xadc;
    unsigned long temp;
    unsigned short VCC_Init = 0, VCC_Zux = 0;

    if (cjLink.chanxLink[index] == LINK_UP)
    {
        channel = cjLink.chanID[index];

        rioid = getRioidL(channel, 0x9);
        if (cj1800Link.z7Link == LINK_UP && rioid)
        {
            Vx7_0_RioReadDataL(channel, 0x9, CJ_FPGA_DONE_SIG, (char *)&done, 8);
            if (done & 0x1)
            {
                cjInf->bitInf[0].v7DoneSig = 1;
            }
            if (done & 0x2)
            {
                cjInf->bitInf[1].v7DoneSig = 1;
            }
        }

        for (; i < CJ_V7_CNT; i++)
        {
            rioid = getRioidL(channel, 0xA + i);
            if (cj1800Link.v7xLink[i] == LINK_UP && rioid)
            {
                Vx7_0_RioReadDataL(channel, 0xA + i, 0xA10000, (char *)&(cjInf->verInf[i].versionNo), 8);
                Vx7_0_RioReadDataL(channel, 0xA + i, 0xA10008, (char *)&(cjInf->verInf[i].buildTime), 8);
                Vx7_0_RioReadDataL(channel, 0xA + i, 0xA10010, (char *)&v7BitCheck, 8);
                Vx7_0_RioReadDataL(channel, 0xA + i, 0xA10018, (char *)&v7Xadc, 8);

                temp = v7Xadc & 0xFFFF;
                cjInf->bitInf[i].temp = temp * 503.975 / 65536.0 - 273.15;
                VCC_Init = (v7Xadc >> 16) & 0xFFFF;
                VCC_Zux = (v7Xadc >> 32) & 0xFFFF;
                cjInf->bitInf[i].vcc = (VCC_Init * 3.0) / 65536.0;
                cjInf->bitInf[i].vcc1p8 = (VCC_Zux * 3.0) / 65536.0;

                // V7至解调板F1 Aurora接口channel_Up标志
                if ((v7BitCheck & 0x8) == 0x8)
                {
                    cjInf->bitInf[i].f1AuroraChannelup = 1;
                }
                else
                {
                    cjInf->bitInf[i].f1AuroraChannelup = 0;
                }

                // V7至解调板F2 Aurora接口channel_Up标志
                if ((v7BitCheck & 0x4) == 0x4)
                {
                    cjInf->bitInf[i].f2AuroraChannelup = 1;
                }
                else
                {
                    cjInf->bitInf[i].f2AuroraChannelup = 0;
                }

                // V7至解调板F3 Aurora接口channel_Up标志
                if ((v7BitCheck & 0x2) == 0x2)
                {
                    cjInf->bitInf[i].f3AuroraChannelup = 1;
                }
                else
                {
                    cjInf->bitInf[i].f3AuroraChannelup = 0;
                }

                // V7至解调板F4 Aurora接口channel_Up标志
                if ((v7BitCheck & 0x1) == 0x1)
                {
                    cjInf->bitInf[i].f4AuroraChannelup = 1;
                }
                else
                {
                    cjInf->bitInf[i].f4AuroraChannelup = 0;
                }

                // V7至Z7 Aurora接口channel_Up标志
                if ((v7BitCheck & 0x10) == 0x10)
                {
                    cjInf->bitInf[i].z7AuroraChannelup = 1;
                }
                else
                {
                    cjInf->bitInf[i].z7AuroraChannelup = 0;
                }

                // V7至SRIO Link_Initialized标志
                if ((v7BitCheck & 0x20) == 0x20)
                {
                    cjInf->bitInf[i].v7SrioLinkInitialized = 1;
                }
                else
                {
                    cjInf->bitInf[i].v7SrioLinkInitialized = 0;
                }

                // 晶振时钟MMCMLOCK标志
                if ((v7BitCheck & 0x40) == 0x40)
                {
                    cjInf->bitInf[i].jzMMCMLOCK = 1;
                }
                else
                {
                    cjInf->bitInf[i].jzMMCMLOCK = 0;
                }

                // AD时钟MMCMLOCK标志
                if ((v7BitCheck & 0x80) == 0x80)
                {
                    cjInf->bitInf[i].adMMCMLOCK = 1;
                }
                else
                {
                    cjInf->bitInf[i].adMMCMLOCK = 0;
                }

                // ADC_1建链标志
                if ((v7BitCheck & 0x100) == 0x100)
                {
                    cjInf->bitInf[i].adc_1Link = 1;
                }
                else
                {
                    cjInf->bitInf[i].adc_1Link = 0;
                }

                // ADC_2建链标志
                if ((v7BitCheck & 0x200) == 0x200)
                {
                    cjInf->bitInf[i].adc_2Link = 1;
                }
                else
                {
                    cjInf->bitInf[i].adc_2Link = 0;
                }

                // ADC_1接收使能有效
                if ((v7BitCheck & 0x400) == 0x400)
                {
                    cjInf->bitInf[i].adc_1RxEn = 1;
                }
                else
                {
                    cjInf->bitInf[i].adc_1RxEn = 0;
                }

                // ADC_2接收使能有效
                if ((v7BitCheck & 0x800) == 0x800)
                {
                    cjInf->bitInf[i].adc_2RxEn = 1;
                }
                else
                {
                    cjInf->bitInf[i].adc_2RxEn = 0;
                }

                // DDR C0 建链
                if ((v7BitCheck & 0x1000) == 0x1000)
                {
                    cjInf->bitInf[i].ddr_c0Link = 1;
                }
                else
                {
                    cjInf->bitInf[i].ddr_c0Link = 0;
                }

                // DDR C1 建链
                if ((v7BitCheck & 0x2000) == 0x2000)
                {
                    cjInf->bitInf[i].ddr_c1Link = 1;
                }
                else
                {
                    cjInf->bitInf[i].ddr_c1Link = 0;
                }
            }
        }
    }
}

#define CJ_V7_VERCNT 3
#define MAX_LEN 32
const char cjVerInf[CJ_V7_VERCNT][MAX_LEN] = {"A星星间链路版本", "A星跳频信号预处理版本", "AD上行采集版本"};

void showHealthInf(const bothHealthRecord_t *data)
{
    int i = 0, verNo = 0;
    
    printf("[CPU板]:\n");
    printf(" -\n CPU核心温度: %.2f\n", data->cpuHealth.temp);
    printf(" CPU占用率: %.2f\n", data->cpuHealth.usage);
    printf(" CPU板k7温度: %.2lf\n", data->cpuHealth.k7Temp);
    printf(" CPU内存总量: %.2lfGB 已使用: %.2lfGB 可用: %.2lfGB\n", data->cpuHealth.cpuMem.total_gb, data->cpuHealth.cpuMem.used_gb, data->cpuHealth.cpuMem.available_gb);
    printf(" 磁盘内存总量: %.2lfGB 已使用: %.2lfGB 可用: %.2lfGB\n", data->cpuHealth.exDisk.total_gb, data->cpuHealth.exDisk.used_gb, data->cpuHealth.exDisk.available_gb);
    printf(" -\n CPU板-解调板1 槽位(10) 通道ID: %d 建链状态: %s\n", data->cpuHealth.jtLinkSta.chanID[0], data->cpuHealth.jtLinkSta.chanxLink[0] ? "LINK UP" : "LINK DOWN");
    printf(" CPU板-解调板2 槽位(11) 通道ID: %d 建链状态: %s\n", data->cpuHealth.jtLinkSta.chanID[1], data->cpuHealth.jtLinkSta.chanxLink[1] ? "LINK UP" : "LINK DOWN");
    printf(" CPU板-解调板3 槽位(12) 通道ID: %d 建链状态: %s\n", data->cpuHealth.jtLinkSta.chanID[2], data->cpuHealth.jtLinkSta.chanxLink[2] ? "LINK UP" : "LINK DOWN");
    printf(" CPU板-解调板4 槽位(13) 通道ID: %d 建链状态: %s\n", data->cpuHealth.jtLinkSta.chanID[3], data->cpuHealth.jtLinkSta.chanxLink[3] ? "LINK UP" : "LINK DOWN");
    printf(" CPU板-采集板1 槽位(15) 通道ID: %d 建链状态: %s\n", data->cpuHealth.cjLinkSta.chanID[0], data->cpuHealth.cjLinkSta.chanxLink[0] ? "LINK UP" : "LINK DOWN");
    printf(" CPU板-采集板2 槽位(16) 通道ID: %d 建链状态: %s\n", data->cpuHealth.cjLinkSta.chanID[1], data->cpuHealth.cjLinkSta.chanxLink[1] ? "LINK UP" : "LINK DOWN");
    printf(" -\n CPU板-采集板1(内部) [sw1800和Z7: %s]    [sw1800和V7A: %s]    [sw1800和V7B: %s]\n", data->cpuHealth.cj1800Sta[0].z7Link ? "LINK UP" : "LINK DOWN", data->cpuHealth.cj1800Sta[0].v7xLink[0] ? "LINK UP" : "LINK DOWN", data->cpuHealth.cj1800Sta[0].v7xLink[1] ? "LINK UP" : "LINK DOWN");
    printf(" CPU板-采集板2(内部) [sw1800和Z7: %s]    [sw1800和V7A: %s]    [sw1800和V7B: %s]\n", data->cpuHealth.cj1800Sta[1].z7Link ? "LINK UP" : "LINK DOWN", data->cpuHealth.cj1800Sta[1].v7xLink[0] ? "LINK UP" : "LINK DOWN", data->cpuHealth.cj1800Sta[1].v7xLink[1] ? "LINK UP" : "LINK DOWN");

    printf("\n[RTM板]:\n");
    printf(" -\n RTM板温度:%.2lf\n", data->rtmHealth.temp);
    printf(" RTM板建链:%04X\n", data->rtmHealth.rtmFlowInf.linkStatus);
    printf(" 采集板1-RTM板-大容量存储 实时流量:%dMB/s 发送数据量:%dMB 接收数据量:%dMB\n", (data->rtmHealth.rtmFlowInf.chan0RateKB / 1024),
           (data->rtmHealth.rtmFlowInf.chan0TxNumKB / 1024), (data->rtmHealth.rtmFlowInf.chan0RxNumKB / 1024));
    printf(" 采集板2-RTM板-大容量存储 实时流量:%dMB/s 发送数据量:%dMB 接收数据量:%dMB\n", (data->rtmHealth.rtmFlowInf.chan1RateKB / 1024),
           (data->rtmHealth.rtmFlowInf.chan1TxNumKB / 1024), (data->rtmHealth.rtmFlowInf.chan1RxNumKB / 1024));

    printf("\n[解调板]:\n");
    for (int boardNo = 0; boardNo < JTBOARD_CNT; boardNo++)
    {
        for (i = 0; i < JT_V7_CNT; i++)
        {
            printf(" -\n 解调板%d F%d DONE信号:                 %X \r\n", boardNo + 1, i + 1, data->jtHealth[boardNo].bitInf[i].fpgaDoneSig);
            printf(" 解调板%d F%d: FPGA Bit 编译时间:       %04d-%02d-%02d %02d:%02d:%02d\n", boardNo + 1, i + 1,
                   2000 + data->jtHealth[boardNo].verInf[i].buildTime.btime_t.year, data->jtHealth[boardNo].verInf[i].buildTime.btime_t.mon,
                   data->jtHealth[boardNo].verInf[i].buildTime.btime_t.day, data->jtHealth[boardNo].verInf[i].buildTime.btime_t.hour,
                   data->jtHealth[boardNo].verInf[i].buildTime.btime_t.min, data->jtHealth[boardNo].verInf[i].buildTime.btime_t.sec);

            printf(" 解调板%d F%d: FPGA Bit 版本号:         %08X \r\n", boardNo + 1, i + 1, data->jtHealth[boardNo].verInf[i].versionNo);
            printf(" 解调板%d F%d: FPGA X6 AuroraLaneUp:    %08X \r\n", boardNo + 1, i + 1, data->jtHealth[boardNo].bitInf[i].alu);
            printf(" 解调板%d F%d: FPGA X6 AuroraChannelUp: %08X \r\n", boardNo + 1, i + 1, data->jtHealth[boardNo].bitInf[i].acu);
            printf(" 解调板%d F%d: FPGA TEMPRATURE:         %.3f\r\n", boardNo + 1, i + 1, data->jtHealth[boardNo].bitInf[i].temp);
            printf(" 解调板%d F%d: FPGA 1V VCC:             %.3f \r\n", boardNo + 1, i + 1, data->jtHealth[boardNo].bitInf[i].vcc);
            printf(" 解调板%d F%d: FPGA 1.8V VCC:           %.3f \r\n", boardNo + 1, i + 1, data->jtHealth[boardNo].bitInf[i].vcc1p8);
        }
    }
    
    printf("\n[采集板]:\n");
    for (int boardNo = 0; boardNo < CJBOARD_CNT; boardNo++)
    {
        for (i = 0; i < CJ_V7_CNT; i++)
        {
            printf(" -\n 采集板%d %s DONE信号:                       %X \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].v7DoneSig);
            printf(" 采集板%d %s: FPGA Bit 编译时间:             %04d-%02d-%02d %02d:%02d:%02d\n", boardNo + 1, v7Name[i],
                    2000 + data->cjHealth[boardNo].verInf[i].buildTime.btime_t.year, data->cjHealth[boardNo].verInf[i].buildTime.btime_t.mon,
                    data->cjHealth[boardNo].verInf[i].buildTime.btime_t.day, data->cjHealth[boardNo].verInf[i].buildTime.btime_t.hour,
                    data->cjHealth[boardNo].verInf[i].buildTime.btime_t.min, data->cjHealth[boardNo].verInf[i].buildTime.btime_t.sec);

            verNo = ((data->cjHealth[boardNo].verInf[i].versionNo >> 48) & 0xFFFF) % 0xA1;
            printf(" 采集板%d %s: FPGA Bit 版本:                 %X - %s\r\n", boardNo + 1, v7Name[i], verNo + 0xA1, cjVerInf[verNo]);
            printf(" 采集板%d %s: 至F1 Aurora接口CHANNEL UP标志: %x\r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].f1AuroraChannelup);
            printf(" 采集板%d %s: 至F2 Aurora接口CHANNEL UP标志: %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].f2AuroraChannelup);
            printf(" 采集板%d %s: 至F3 Aurora接口CHANNEL UP标志: %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].f3AuroraChannelup);
            printf(" 采集板%d %s: 至F4 Aurora接口CHANNEL UP标志: %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].f4AuroraChannelup);
            printf(" 采集板%d %s: 至Z7 Aurora接口CHANNEL UP标志: %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].z7AuroraChannelup);
            printf(" 采集板%d %s: 至SRIO Link_Initialized标志:   %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].v7SrioLinkInitialized);
            printf(" 采集板%d %s: 晶振时钟MMCMLOCK标志:          %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].jzMMCMLOCK);
            printf(" 采集板%d %s: AD时钟MMCMLOCK标志:            %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].adMMCMLOCK);
            printf(" 采集板%d %s: ADC_1建链标志:                 %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].adc_1Link);
            printf(" 采集板%d %s: ADC_2建链标志:                 %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].adc_2Link);
            printf(" 采集板%d %s: ADC_1接收使能有效:             %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].adc_1RxEn);
            printf(" 采集板%d %s: ADC_2接收使能有效:             %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].adc_2RxEn);
            printf(" 采集板%d %s: DDR C0 建链:                   %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].ddr_c0Link);
            printf(" 采集板%d %s: DDR C1 建链标志:               %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].ddr_c1Link);
            printf(" 采集板%d %s: FPGA TEMPRATURE:               %.3f\r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].temp);
            printf(" 采集板%d %s: FPGA 1V VCC:                   %.3f \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].vcc);
            printf(" 采集板%d %s: FPGA 1.8V VCC:                 %.3f \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].vcc1p8);        
        }
    }
}

void recordHealthInf(const bothHealthRecord_t *data, FILE *file)
{
    int i = 0, verNo = 0;
    
    fprintf(file, "[CPU板]:\n");
    fprintf(file, " -\n CPU核心温度: %.2f\n", data->cpuHealth.temp);
    fprintf(file, " CPU占用率: %.2f\n", data->cpuHealth.usage);
    fprintf(file, " CPU板k7温度: %.2lf\n", data->cpuHealth.k7Temp);
    fprintf(file, " CPU内存总量: %.2lfGB 已使用: %.2lfGB 可用: %.2lfGB\n", data->cpuHealth.cpuMem.total_gb, data->cpuHealth.cpuMem.used_gb, data->cpuHealth.cpuMem.available_gb);
    fprintf(file, " 磁盘内存总量: %.2lfGB 已使用: %.2lfGB 可用: %.2lfGB\n", data->cpuHealth.exDisk.total_gb, data->cpuHealth.exDisk.used_gb, data->cpuHealth.exDisk.available_gb);
    fprintf(file, " -\n CPU板-解调板1 槽位(10) 通道ID: %d 建链状态: %s\n", data->cpuHealth.jtLinkSta.chanID[0], data->cpuHealth.jtLinkSta.chanxLink[0] ? "LINK UP" : "LINK DOWN");
    fprintf(file, " CPU板-解调板2 槽位(11) 通道ID: %d 建链状态: %s\n", data->cpuHealth.jtLinkSta.chanID[1], data->cpuHealth.jtLinkSta.chanxLink[1] ? "LINK UP" : "LINK DOWN");
    fprintf(file, " CPU板-解调板3 槽位(12) 通道ID: %d 建链状态: %s\n", data->cpuHealth.jtLinkSta.chanID[2], data->cpuHealth.jtLinkSta.chanxLink[2] ? "LINK UP" : "LINK DOWN");
    fprintf(file, " CPU板-解调板4 槽位(13) 通道ID: %d 建链状态: %s\n", data->cpuHealth.jtLinkSta.chanID[3], data->cpuHealth.jtLinkSta.chanxLink[3] ? "LINK UP" : "LINK DOWN");
    fprintf(file, " CPU板-采集板1 槽位(15) 通道ID: %d 建链状态: %s\n", data->cpuHealth.cjLinkSta.chanID[0], data->cpuHealth.cjLinkSta.chanxLink[0] ? "LINK UP" : "LINK DOWN");
    fprintf(file, " CPU板-采集板2 槽位(16) 通道ID: %d 建链状态: %s\n", data->cpuHealth.cjLinkSta.chanID[1], data->cpuHealth.cjLinkSta.chanxLink[1] ? "LINK UP" : "LINK DOWN");
    fprintf(file, " -\n CPU板-采集板1(内部) [sw1800和Z7: %s]    [sw1800和V7A: %s]    [sw1800和V7B: %s]\n", data->cpuHealth.cj1800Sta[0].z7Link ? "LINK UP" : "LINK DOWN", data->cpuHealth.cj1800Sta[0].v7xLink[0] ? "LINK UP" : "LINK DOWN", data->cpuHealth.cj1800Sta[0].v7xLink[1] ? "LINK UP" : "LINK DOWN");
    fprintf(file, " CPU板-采集板2(内部) [sw1800和Z7: %s]    [sw1800和V7A: %s]    [sw1800和V7B: %s]\n", data->cpuHealth.cj1800Sta[1].z7Link ? "LINK UP" : "LINK DOWN", data->cpuHealth.cj1800Sta[1].v7xLink[0] ? "LINK UP" : "LINK DOWN", data->cpuHealth.cj1800Sta[1].v7xLink[1] ? "LINK UP" : "LINK DOWN");

    fprintf(file, "\n[RTM板]:\n");
    fprintf(file, " -\n RTM板温度:%.2lf\n", data->rtmHealth.temp);
    fprintf(file, " RTM板建链:%04X\n", data->rtmHealth.rtmFlowInf.linkStatus);
    fprintf(file, " 采集板1-RTM板-大容量存储 实时流量:%dMB/s 发送数据量:%dMB 接收数据量:%dMB\n", (data->rtmHealth.rtmFlowInf.chan0RateKB / 1024),
           (data->rtmHealth.rtmFlowInf.chan0TxNumKB / 1024), (data->rtmHealth.rtmFlowInf.chan0RxNumKB / 1024));
    fprintf(file, " 采集板2-RTM板-大容量存储 实时流量:%dMB/s 发送数据量:%dMB 接收数据量:%dMB\n", (data->rtmHealth.rtmFlowInf.chan1RateKB / 1024),
           (data->rtmHealth.rtmFlowInf.chan1TxNumKB / 1024), (data->rtmHealth.rtmFlowInf.chan1RxNumKB / 1024));

    fprintf(file, "\n[解调板]:\n");
    for (int boardNo = 0; boardNo < JTBOARD_CNT; boardNo++)
    {
        for (i = 0; i < JT_V7_CNT; i++)
        {
            fprintf(file, " -\n 解调板%d F%d DONE信号:                 %X \r\n", boardNo + 1, i + 1, data->jtHealth[boardNo].bitInf[i].fpgaDoneSig);
            fprintf(file, " 解调板%d F%d: FPGA Bit 编译时间:       %04d-%02d-%02d %02d:%02d:%02d\n", boardNo + 1, i + 1,
                   2000 + data->jtHealth[boardNo].verInf[i].buildTime.btime_t.year, data->jtHealth[boardNo].verInf[i].buildTime.btime_t.mon,
                   data->jtHealth[boardNo].verInf[i].buildTime.btime_t.day, data->jtHealth[boardNo].verInf[i].buildTime.btime_t.hour,
                   data->jtHealth[boardNo].verInf[i].buildTime.btime_t.min, data->jtHealth[boardNo].verInf[i].buildTime.btime_t.sec);

            fprintf(file, " 解调板%d F%d: FPGA Bit 版本号:         %08X \r\n", boardNo + 1, i + 1, data->jtHealth[boardNo].verInf[i].versionNo);
            fprintf(file, " 解调板%d F%d: FPGA X6 AuroraLaneUp:    %08X \r\n", boardNo + 1, i + 1, data->jtHealth[boardNo].bitInf[i].alu);
            fprintf(file, " 解调板%d F%d: FPGA X6 AuroraChannelUp: %08X \r\n", boardNo + 1, i + 1, data->jtHealth[boardNo].bitInf[i].acu);
            fprintf(file, " 解调板%d F%d: FPGA TEMPRATURE:         %.3f\r\n", boardNo + 1, i + 1, data->jtHealth[boardNo].bitInf[i].temp);
            fprintf(file, " 解调板%d F%d: FPGA 1V VCC:             %.3f \r\n", boardNo + 1, i + 1, data->jtHealth[boardNo].bitInf[i].vcc);
            fprintf(file, " 解调板%d F%d: FPGA 1.8V VCC:           %.3f \r\n", boardNo + 1, i + 1, data->jtHealth[boardNo].bitInf[i].vcc1p8);
        }
    }
    
    fprintf(file, "\n[采集板]:\n");
    for (int boardNo = 0; boardNo < CJBOARD_CNT; boardNo++)
    {
        for (i = 0; i < CJ_V7_CNT; i++)
        {
            fprintf(file, " -\n 采集板%d %s DONE信号:                       %X \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].v7DoneSig);
            fprintf(file, " 采集板%d %s: FPGA Bit 编译时间:             %04d-%02d-%02d %02d:%02d:%02d\n", boardNo + 1, v7Name[i],
                    2000 + data->cjHealth[boardNo].verInf[i].buildTime.btime_t.year, data->cjHealth[boardNo].verInf[i].buildTime.btime_t.mon,
                    data->cjHealth[boardNo].verInf[i].buildTime.btime_t.day, data->cjHealth[boardNo].verInf[i].buildTime.btime_t.hour,
                    data->cjHealth[boardNo].verInf[i].buildTime.btime_t.min, data->cjHealth[boardNo].verInf[i].buildTime.btime_t.sec);

            verNo = ((data->cjHealth[boardNo].verInf[i].versionNo >> 48) & 0xFFFF) % 0xA1;
            fprintf(file, " 采集板%d %s: FPGA Bit 版本:                 %X - %s\r\n", boardNo + 1, v7Name[i], verNo + 0xA1, cjVerInf[verNo]);
            fprintf(file, " 采集板%d %s: 至F1 Aurora接口CHANNEL UP标志: %x\r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].f1AuroraChannelup);
            fprintf(file, " 采集板%d %s: 至F2 Aurora接口CHANNEL UP标志: %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].f2AuroraChannelup);
            fprintf(file, " 采集板%d %s: 至F3 Aurora接口CHANNEL UP标志: %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].f3AuroraChannelup);
            fprintf(file, " 采集板%d %s: 至F4 Aurora接口CHANNEL UP标志: %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].f4AuroraChannelup);
            fprintf(file, " 采集板%d %s: 至Z7 Aurora接口CHANNEL UP标志: %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].z7AuroraChannelup);
            fprintf(file, " 采集板%d %s: 至SRIO Link_Initialized标志:   %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].v7SrioLinkInitialized);
            fprintf(file, " 采集板%d %s: 晶振时钟MMCMLOCK标志:          %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].jzMMCMLOCK);
            fprintf(file, " 采集板%d %s: AD时钟MMCMLOCK标志:            %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].adMMCMLOCK);
            fprintf(file, " 采集板%d %s: ADC_1建链标志:                 %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].adc_1Link);
            fprintf(file, " 采集板%d %s: ADC_2建链标志:                 %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].adc_2Link);
            fprintf(file, " 采集板%d %s: ADC_1接收使能有效:             %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].adc_1RxEn);
            fprintf(file, " 采集板%d %s: ADC_2接收使能有效:             %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].adc_2RxEn);
            fprintf(file, " 采集板%d %s: DDR C0 建链:                   %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].ddr_c0Link);
            fprintf(file, " 采集板%d %s: DDR C1 建链标志:               %x \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].ddr_c1Link);
            fprintf(file, " 采集板%d %s: FPGA TEMPRATURE:               %.3f\r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].temp);
            fprintf(file, " 采集板%d %s: FPGA 1V VCC:                   %.3f \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].vcc);
            fprintf(file, " 采集板%d %s: FPGA 1.8V VCC:                 %.3f \r\n", boardNo + 1, v7Name[i], data->cjHealth[boardNo].bitInf[i].vcc1p8);        
        }
    }
}

// CPU板/RTM板/解调板/采集板健康管理信息汇总
void gatherDeviceHealthInf(bothHealthRecord_t *data)
{
    int i = 0;

    if (data != NULL)
    {
        memset(data, 0, sizeof(bothHealthRecord_t));
    }
    
    getCpuBoardHealthInf(&data->cpuHealth);
    
    getRtmBoardHealthInf(&data->rtmHealth);
    
    for (; i < JTBOARD_CNT; i++)
    {
        getJtBitInf(&data->jtHealth[i], data->cpuHealth.jtLinkSta, i);
    }

    for (i = 0; i < CJBOARD_CNT; i++)
    {
        getCjBitInf(&data->cjHealth[i], data->cpuHealth.cjLinkSta, data->cpuHealth.cj1800Sta[i], i);
    }
}

/***************************************************  **********************************************/

// 解调板数据信息获取解析
void sysBitCheckJT(char SlotId)
{
    unsigned short channel;
    int val, link;
    unsigned short rioid;
    unsigned long ver[4];
    Time_t time;
    unsigned long ALU[4];
    unsigned long ACU[4];
    unsigned long DONE;
    unsigned long temp;
    unsigned long vcc1;
    unsigned long vcc1p8;
    double TempV = 0.0;
    double VccV = 0.0;
    channel = SlotId - 1;

    printf("\n");
    MAINT_RD_REG(channel, 0x22, val);
    link = ((val >> 8) & 0x3);
    if (link == 3) // link了才读
    {
        rioid = getRioidL(channel, 0xC); // 根据逻辑ID查找物理ID
        if (rioid)                       // 节点存在
        {
            memset(&time, 0, sizeof(Time_t));
            Vx7_0_RioReadDataL(channel, 0xC, 0xF10000 * 8, (char *)&time.btime, 8);
            printf("F1: FPGA Bit 编译时间: %04d-%02d-%02d %02d:%02d:%02d\n",
                   2000 + time.btime_t.year, time.btime_t.mon, time.btime_t.day,
                   time.btime_t.hour, time.btime_t.min, time.btime_t.sec);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF10001 * 8, (char *)&ver[0], 8);
            printf("F1: FPGA Bit 版本号: %08lX \r\n", ver[0]);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF10002 * 8, (char *)&ALU[0], 8);
            printf("F1: FPGA X6 AuroraLaneUp: %08lX \r\n", ALU[0]);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF10003 * 8, (char *)&ACU[0], 8);
            printf("F1: FPGA X6 AuroraChannelUp: %08lX \r\n", ACU[0]);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF10005 * 8, (char *)&temp, 8);
            // TempV = temp * 0.324 - 273.15;
            TempV = temp * 503.975 / 65536.0 - 273.15;
            printf("F1: FPGA TEMPRATURE: %08lX : %.3f\r\n", temp, TempV);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF10006 * 8, (char *)&vcc1, 8);
            //            VccV = vcc1 * 0.035 / 4096;
            VccV = vcc1 * 3.0 / 65536.0;
            printf("F1: FPGA 1V VCC:     %08lX : %.3f \r\n", vcc1, VccV);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF10007 * 8, (char *)&vcc1p8, 8);
            //            VccV = vcc1p8 * 0.035 / 4096;
            VccV = vcc1p8 * 3.0 / 65536.0;
            printf("F1: FPGA 1.8V VCC:   %08lX : %.3f \r\n", vcc1p8, VccV);
            printf("\n");

            memset(&time, 0, sizeof(Time_t));
            Vx7_0_RioReadDataL(channel, 0xC, 0xF20000 * 8, (char *)&time.btime, 8);
            printf("F2: FPGA Bit 编译时间: %04d-%02d-%02d %02d:%02d:%02d\n",
                   2000 + time.btime_t.year, time.btime_t.mon, time.btime_t.day,
                   time.btime_t.hour, time.btime_t.min, time.btime_t.sec);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF20001 * 8, (char *)&ver[1], 8);
            printf("F2: FPGA Bit 版本号: %08lX  \r\n", ver[1]);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF20002 * 8, (char *)&ALU[1], 8);
            printf("F2: FPGA X6 AuroraLaneUp: %08lX \r\n", ALU[1]);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF20003 * 8, (char *)&ACU[1], 8);
            printf("F2: FPGA X6 AuroraChannelUp: %08lX \r\n", ACU[1]);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF20005 * 8, (char *)&temp, 8);
            // TempV = temp * 0.324 - 273.15;
            TempV = temp * 503.975 / 65536.0 - 273.15;
            printf("F2: FPGA TEMPRATURE: %08lX : %.3f\r\n", temp, TempV);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF20006 * 8, (char *)&vcc1, 8);
            //            VccV = vcc1 * 0.035 / 4096;
            VccV = vcc1 * 3.0 / 65536.0;
            printf("F2: FPGA 1V VCC:     %08lX : %.3f \r\n", vcc1, VccV);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF20007 * 8, (char *)&vcc1p8, 8);
            //            VccV = vcc1p8 * 0.035 / 4096;
            VccV = vcc1p8 * 3.0 / 65536.0;
            printf("F2: FPGA 1.8V VCC:   %08lX : %.3f \r\n", vcc1p8, VccV);
            printf("\n");

            memset(&time, 0, sizeof(Time_t));
            Vx7_0_RioReadDataL(channel, 0xC, 0xF30000 * 8, (char *)&time.btime, 8);
            printf("F3: FPGA Bit 编译时间: %04d-%02d-%02d %02d:%02d:%02d\n",
                   2000 + time.btime_t.year, time.btime_t.mon, time.btime_t.day,
                   time.btime_t.hour, time.btime_t.min, time.btime_t.sec);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF30001 * 8, (char *)&ver[2], 8);
            printf("F3: FPGA Bit 版本号: %08lX  \r\n", ver[2]);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF30002 * 8, (char *)&ALU[2], 8);
            printf("F3: FPGA X6 AuroraLaneUp: %08lX \r\n", ALU[2]);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF30003 * 8, (char *)&ACU[2], 8);
            printf("F3: FPGA X6 AuroraChannelUp: %08lX \r\n", ACU[2]);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF30004 * 8, (char *)&DONE, 8);
            printf("F3: FPGA X6 DONE: %08lX \r\n", DONE);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF30005 * 8, (char *)&temp, 8);
            // TempV = temp * 0.324 - 273.15;
            TempV = temp * 503.975 / 65536.0 - 273.15;
            printf("F3: FPGA TEMPRATURE: %08lX : %.3f\r\n", temp, TempV);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF30006 * 8, (char *)&vcc1, 8);
            //            VccV = vcc1 * 0.035 / 4096;
            VccV = vcc1 * 3.0 / 65536.0;
            printf("F3: FPGA 1V VCC:     %08lX : %.3f \r\n", vcc1, VccV);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF30007 * 8, (char *)&vcc1p8, 8);
            //            VccV = vcc1p8 * 0.035 / 4096;
            VccV = vcc1p8 * 3.0 / 65536.0;
            printf("F3: FPGA 1.8V VCC:   %08lX : %.3f \r\n", vcc1p8, VccV);

            printf("\n");

            memset(&time, 0, sizeof(Time_t));
            Vx7_0_RioReadDataL(channel, 0xC, 0xF40000 * 8, (char *)&time.btime, 8);
            printf("F4: FPGA Bit 编译时间: %04d-%02d-%02d %02d:%02d:%02d\n",
                   2000 + time.btime_t.year, time.btime_t.mon, time.btime_t.day,
                   time.btime_t.hour, time.btime_t.min, time.btime_t.sec);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF40001 * 8, (char *)&ver[3], 8);
            printf("F4: FPGA Bit 版本号: %08lX  \r\n", ver[3]);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF40002 * 8, (char *)&ALU[3], 8);
            printf("F4: FPGA X6 AuroraLaneUp: %08lX \r\n", ALU[3]);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF40003 * 8, (char *)&ACU[3], 8);
            printf("F4: FPGA X6 AuroraChannelUp: %08lX \r\n", ACU[3]);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF40005 * 8, (char *)&temp, 8);
            // TempV = temp * 0.324 - 273.15;
            TempV = temp * 503.975 / 65536.0 - 273.15;
            printf("F4: FPGA TEMPRATURE: %08lX : %.3f\r\n", temp, TempV);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF40006 * 8, (char *)&vcc1, 8);
            //            VccV = vcc1 * 0.035 / 4096;
            VccV = vcc1 * 3.0 / 65536.0;
            printf("F4: FPGA 1V VCC:     %08lX : %.3f \r\n", vcc1, VccV);
            Vx7_0_RioReadDataL(channel, 0xC, 0xF40007 * 8, (char *)&vcc1p8, 8);
            //            VccV = vcc1p8 * 0.035 / 4096;
            VccV = vcc1p8 * 3.0 / 65536.0;
            printf("F4: FPGA 1.8V VCC:   %08lX : %.3f \r\n", vcc1p8, VccV);
            printf("\n");
        }
    }
}

void sysBitCheck(char SlotId)
{
    unsigned short channel;
    int val, link;
    unsigned short rioid;
    unsigned long long ver[2];
    unsigned long long z7BitCheck;
    unsigned long long v7BitCheck[2];
    unsigned long long v7Xadc[2];
    Time_t time;
    unsigned short temp = 0, VCC_Init = 0, VCC_Zux = 0;
    double TempV = 0.0;

    channel = SlotId - 1;
    printf("channel:%d\r\n", channel);

    MAINT_RD_REG(channel, 0x22, val);
    link = ((val >> 8) & 0x3);
    if (link == 3) // link了才读
    {
        rioid = getRioidL(channel, 0x9); // 根据逻辑ID查找物理ID
        if (rioid)                       // 节点存在
        {
            Vx7_0_RioReadDataL(channel, 0x9, 0xB10000, (char *)&z7BitCheck, 8);
            if (z7BitCheck & 0x1)
            {
                printf("F1加载完成\r\n");
            }
            if (z7BitCheck & 0x2)
            {
                printf("F2加载完成\r\n");
            }
        }
        // usleep(100 * 1000);
        rioid = getRioidL(channel, 0xA); // 根据逻辑ID查找物理ID
        if (rioid)                       // 节点存在
        {
            memset(&time, 0, sizeof(Time_t));
            Vx7_0_RioReadDataL(channel, 0xA, 0xA10000, (char *)&ver[0], 8);
            Vx7_0_RioReadDataL(channel, 0xA, 0xA10008, (char *)&time.btime, 8);
            Vx7_0_RioReadDataL(channel, 0xA, 0xA10010, (char *)&v7BitCheck[0], 8);
            Vx7_0_RioReadDataL(channel, 0xA, 0xA10018, (char *)&v7Xadc[0], 8);

            temp = v7Xadc[0] & 0xFFFF;
            TempV = temp * 503.975 / 65536.0 - 273.15;
            VCC_Init = (v7Xadc[0] >> 16) & 0xFFFF;
            VCC_Zux = (v7Xadc[0] >> 32) & 0xFFFF;

            if (((ver[0] >> 48) & 0xFFFF) == 0xA1)
                printf("F1：A星星间链路版本：\r\n");
            else if (((ver[0] >> 48) & 0xFFFF) == 0xA2)
                printf("F1：A星跳频信号预处理版本：\r\n");
            else if (((ver[0] >> 48) & 0xFFFF) == 0xA3)
                printf("F1：AD上行采集版本：\r\n");

            printf("F1：Version: %lld.%lld.%lld \r\n", (ver[0] >> 32) & 0xFFFF, (ver[0] >> 16) & 0xFFFF, ver[0] & 0xFFFF);
            printf("F1：Timer: %04d-%02d-%02d %02d:%02d:%02d\n",
                   2000 + time.btime_t.year, time.btime_t.mon, time.btime_t.day,
                   time.btime_t.hour, time.btime_t.min, time.btime_t.sec);

            if ((v7BitCheck[0] & 0x8) == 0x8)
                printf("F1：V7至解调板F1 Aurora接口channel_Up标志：已建链\r\n");
            else
                printf("F1：V7至解调板F1 Aurora接口channel_Up标志：未建链\r\n");

            if ((v7BitCheck[0] & 0x4) == 0x4)
                printf("F1：V7至解调板F2 Aurora接口channel_Up标志：已建链\r\n");
            else
                printf("F1：V7至解调板F2 Aurora接口channel_Up标志：未建链\r\n");

            if ((v7BitCheck[0] & 0x2) == 0x2)
                printf("F1：V7至解调板F3 Aurora接口channel_Up标志：已建链\r\n");
            else
                printf("F1：V7至解调板F3 Aurora接口channel_Up标志：未建链\r\n");

            if ((v7BitCheck[0] & 0x1) == 0x1)
                printf("F1：V7至解调板F4 Aurora接口channel_Up标志：已建链\r\n");
            else
                printf("F1：V7至解调板F4 Aurora接口channel_Up标志：未建链\r\n");

            if ((v7BitCheck[0] & 0x10) == 0x10)
                printf("F1：V7至Z7 Aurora接口channel_Up标志：已建链\r\n");
            else
                printf("F1：V7至Z7 Aurora接口channel_Up标志：未建链\r\n");

            if ((v7BitCheck[0] & 0x20) == 0x20)
                printf("F1：V7至SRIO Link_Initialized标志：已建链\r\n");
            else
                printf("F1：V7至SRIO Link_Initialized标志：未建链\r\n");

            if ((v7BitCheck[0] & 0x40) == 0x40)
                printf("F1：晶振时钟MMCMLOCK标志：锁链\r\n");
            else
                printf("F1：晶振时钟MMCMLOCK标志：未锁链\r\n");

            if ((v7BitCheck[0] & 0x80) == 0x80)
                printf("F1：AD时钟MMCMLOCK标志：锁链\r\n");
            else
                printf("F1：AD时钟MMCMLOCK标志：未锁链\r\n");

            if ((v7BitCheck[0] & 0x100) == 0x100)
                printf("F1：ADC_1建链标志：已建链\r\n");
            else
                printf("F1：ADC_1建链标志：未建链\r\n");

            if ((v7BitCheck[0] & 0x200) == 0x200)
                printf("F1：ADC_2建链标志：已建链\r\n");
            else
                printf("F1：ADC_2建链标志：未建链\r\n");

            if ((v7BitCheck[0] & 0x400) == 0x400)
                printf("F1：ADC_1接收使能有效：已建链\r\n");
            else
                printf("F1：ADC_1接收使能有效：未建链\r\n");

            if ((v7BitCheck[0] & 0x800) == 0x800)
                printf("F1：ADC_2接收使能有效：已建链\r\n");
            else
                printf("F1：ADC_2接收使能有效：未建链\r\n");

            if ((v7BitCheck[0] & 0x1000) == 0x1000)
                printf("F1：DDR C0 建链：已建链\r\n");
            else
                printf("F1：DDR C0 建链：未建链\r\n");

            if ((v7BitCheck[0] & 0x2000) == 0x2000)
                printf("F1：DDR C1 建链：已建链\r\n");
            else
                printf("F1：DDR C1 建链：未建链\r\n");

            printf("F1：ddr:0xA10018 : 0x%016llX \r\n", v7Xadc[0]);
            printf("F1：温度: 0x%04X : %.3f \r\n", temp, TempV);
            //            printf("F1：VCC_Init: 0x%04X : %.3f \r\n", VCC_Init, VCC_Init * 0.035);
            printf("F1：VCC_Init: 0x%04X : %.3f \r\n", VCC_Init, (VCC_Init * 3.0) / 65536.0);
            //            printf("F1：VCC_zux:  0x%04X \r\n", VCC_Zux);
            printf("F1：VCC_zux: 0x%08X %.3f\r\n", VCC_Zux, (VCC_Zux * 3.0) / 65536.0);
            printf("\n");
        }

        usleep(100 * 1000);
        rioid = getRioidL(channel, 0xB); // 根据逻辑ID查找物理ID
        if (rioid)                       // 节点存在
        {
            memset(&time, 0, sizeof(Time_t));
            Vx7_0_RioReadDataL(channel, 0xB, 0xA10000, (char *)&ver[1], 8);
            Vx7_0_RioReadDataL(channel, 0xB, 0xA10008, (char *)&time.btime, 8);
            Vx7_0_RioReadDataL(channel, 0xB, 0xA10010, (char *)&v7BitCheck[1], 8);
            Vx7_0_RioReadDataL(channel, 0xB, 0xA10018, (char *)&v7Xadc[1], 8);
            temp = v7Xadc[1] & 0xFFFF;
            TempV = temp * 503.975 / 65536.0 - 273.15;
            VCC_Init = (v7Xadc[1] >> 16) & 0xFFFF;
            VCC_Zux = (v7Xadc[1] >> 32) & 0xFFFF;

            if (((ver[1] >> 48) & 0xFFFF) == 0xA1)
                printf("F2：A星星间链路版本：\r\n");
            else if (((ver[1] >> 48) & 0xFFFF) == 0xA2)
                printf("F2：A星跳频信号预处理版本：\r\n");
            else if (((ver[1] >> 48) & 0xFFFF) == 0xA3)
                printf("F2：AD上行采集版本：\r\n");

            printf("F2：Version: %lld.%lld.%lld \r\n", (ver[1] >> 32) & 0xFFFF, (ver[1] >> 16) & 0xFFFF, ver[1] & 0xFFFF);
            printf("F2：Timer: %04d-%02d-%02d %02d:%02d:%02d\n",
                   2000 + time.btime_t.year, time.btime_t.mon, time.btime_t.day,
                   time.btime_t.hour, time.btime_t.min, time.btime_t.sec);

            if ((v7BitCheck[1] & 0x8) == 0x8)
                printf("F2：V7至解调板F1 Aurora接口channel_Up标志：已建链\r\n");
            else
                printf("F2：V7至解调板F1 Aurora接口channel_Up标志：未建链\r\n");

            if ((v7BitCheck[1] & 0x4) == 0x4)
                printf("F2：V7至解调板F2 Aurora接口channel_Up标志：已建链\r\n");
            else
                printf("F2：V7至解调板F2 Aurora接口channel_Up标志：未建链\r\n");

            if ((v7BitCheck[1] & 0x2) == 0x2)
                printf("F2：V7至解调板F3 Aurora接口channel_Up标志：已建链\r\n");
            else
                printf("F2：V7至解调板F3 Aurora接口channel_Up标志：未建链\r\n");

            if ((v7BitCheck[1] & 0x1) == 0x1)
                printf("F2：V7至解调板F4 Aurora接口channel_Up标志：已建链\r\n");
            else
                printf("F2：V7至解调板F4 Aurora接口channel_Up标志：未建链\r\n");

            if ((v7BitCheck[1] & 0x10) == 0x10)
                printf("F2：V7至Z7 Aurora接口channel_Up标志：已建链\r\n");
            else
                printf("F2：V7至Z7 Aurora接口channel_Up标志：未建链\r\n");

            if ((v7BitCheck[1] & 0x20) == 0x20)
                printf("F2：V7至SRIO Link_Initialized标志：已建链\r\n");
            else
                printf("F2：V7至SRIO Link_Initialized标志：未建链\r\n");

            if ((v7BitCheck[1] & 0x40) == 0x40)
                printf("F2：晶振时钟MMCMLOCK标志：锁链\r\n");
            else
                printf("F2：晶振时钟MMCMLOCK标志：未锁链\r\n");

            if ((v7BitCheck[1] & 0x80) == 0x80)
                printf("F2：AD时钟MMCMLOCK标志：锁链\r\n");
            else
                printf("F2：AD时钟MMCMLOCK标志：未锁链\r\n");

            if ((v7BitCheck[1] & 0x100) == 0x100)
                printf("F2：ADC_1建链标志：已建链\r\n");
            else
                printf("F2：ADC_1建链标志：未建链\r\n");

            if ((v7BitCheck[1] & 0x200) == 0x200)
                printf("F2：ADC_2建链标志：已建链\r\n");
            else
                printf("F2：ADC_2建链标志：未建链\r\n");

            if ((v7BitCheck[1] & 0x400) == 0x400)
                printf("F2：ADC_1接收使能有效：已建链\r\n");
            else
                printf("F2：ADC_1接收使能有效：未建链\r\n");

            if ((v7BitCheck[1] & 0x800) == 0x800)
                printf("F2：ADC_2接收使能有效：已建链\r\n");
            else
                printf("F2：ADC_2接收使能有效：未建链\r\n");

            if ((v7BitCheck[1] & 0x1000) == 0x1000)
                printf("F2：DDR C0 建链：已建链\r\n");
            else
                printf("F2：DDR C0 建链：未建链\r\n");

            if ((v7BitCheck[1] & 0x2000) == 0x2000)
                printf("F2：DDR C1 建链：已建链\r\n");
            else
                printf("F2：DDR C1 建链：未建链\r\n");

            printf("F2：ddr:0xA10018 : 0x%016llX \r\n", v7Xadc[1]);
            printf("F2：温度: 0x%04X : %.3f \r\n", temp, TempV);
            //            printf("F2：VCC_Init: 0x%04X : %.3f \r\n", VCC_Init, VCC_Init * 0.035);
            printf("F2：VCC_Init: 0x%04X : %.3f \r\n", VCC_Init, (VCC_Init * 3.0) / 65536.0);
            //            printf("F2：VCC_zux:  0x%04X \r\n", VCC_Zux);
            printf("F2：VCC_zux:  0x%04X : %.3f\r\n", VCC_Zux, (VCC_Zux * 3.0) / 65536.0);
            printf("\n");
        }
    }
    else
    {
        printf("linx error!\n");
    }
}

