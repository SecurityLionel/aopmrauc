#include "health.h"

struct test{
	        struct cpuHealthInf_t cpuHealth;
        struct rtmHealthInf_t rtmHealth;
        struct jtSigleBoard_t jtHealth[1];
};

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s [-t | -c | -m]\n", argv[0]);
        fprintf(stderr, "  -t : Get CPU temperature\n");
        fprintf(stderr, "  -c : Get CPU usage percentage\n");
        fprintf(stderr, "  -m : Get memory usage\n");
        return 1;
    }

    if (strcmp(argv[1], "-t") == 0)
    {
        float temp = get_cpu_temperature();
        if (temp < 0)
        {
            fprintf(stderr, "Error reading CPU temperature\n");
            return 1;
        }
        printf("CPU Temperature: %.1f°C\n", temp);
    }
    else if (strcmp(argv[1], "-c") == 0)
    {
        float usage = get_cpu_usage();
        printf("CPU Usage: %.2f%%\n", usage);
    }
    else if (strcmp(argv[1], "-m") == 0)
    {
        unsigned long total_mem, used_mem;
        get_memory_usage(&total_mem, &used_mem);
        printf("Memory Usage: %lu MB / %lu MB\n", used_mem / 1024, total_mem / 1024);
    }
    else if (strcmp(argv[1], "-d") == 0)
    {
        printf("disk Usage\n");

        struct disk_usage_t diskInf;

        get_disk_usage(&diskInf);

        printf("total_mem: %.2f GB\n", diskInf.total_gb);
        printf("used: %.2f GB\n", diskInf.used_gb);
        printf("unused: %.2f GB\n", diskInf.available_gb);
    }
    else if (strcmp(argv[1], "-r") == 0)
    {
        // 如果已经初始化过，就不需要了
        boardInitialize(0, 4, 8, 1);

        pthread_t pid;
        cpu_set_t cpuset;
        pthread_attr_t attr;
        struct sched_param param;

        pthread_attr_init(&attr);

        // 修改线程属性对象的调度策略为：先到先服务 SCHED_FIFO
        pthread_attr_setschedpolicy(&attr, SCHED_FIFO);

        param.sched_priority = 80;    // 数字越大优先级越高，如果高于主进程可以降低
        int ret = pthread_attr_setschedparam(&attr, &param);
        if (ret != 0)
        {
            fprintf(stderr, "设置优先级失败: %d\n", ret);
            pthread_attr_destroy(&attr);
            return;
        }

        CPU_ZERO(&cpuset);    // 初始化cpuset

        if (pthread_create(&pid, &attr, recordingHealthInfThread, NULL) != 0)
        {
            printf("ERR:    pthread create failed\n");
            return;
        }

        CPU_SET(16, &cpuset);    // 设置第16个CPU核心
        if (pthread_setaffinity_np(pid, sizeof(cpu_set_t), &cpuset))    // 绑定线程到cpu核
        {
            perror("pthread_setaffinity_np");
        }
    }
    else if (strcmp(argv[1], "-g") == 0)
    {
        boardInitialize(0, 4, 8, 1);

        bothHealthRecord_t res;

        printf("************************************************************\n\n");

        gatherDeviceHealthInf(&res);
	
        showHealthInf(&res);
    }else if(strcmp(argv[1], "-p") == 0){
    	printf("sizeof(float):%d    sizeof(double):%d sizeof(long):%d\n sizeof(bothHealthRecord_t):%d\n sizeof(struct cpuHealthInf_t):%d\n \
	sizeof(struct rtmHealthInf_t):%d\n", sizeof(float), sizeof(double), sizeof(struct test), sizeof(bothHealthRecord_t), \
	sizeof(struct cpuHealthInf_t),  sizeof(struct rtmHealthInf_t)); 
    }
    else
    {
        fprintf(stderr, "Invalid option\n");
        return 1;
    }

    while (1)
        ;
    return 0;
}

