#include "p2sFunc.h"
// #include "thread_pool.h"
// #include "ring_buffer.h"
#include "dataTrans.h"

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
#include <sched.h>
#include <stdint.h>
#include <sys/sysinfo.h>
#include <pthread.h>

#define SIZE_1MB (1024 * 1024)
#define SIZE_1KB 1024
#define DB_SIZE 4

#define TEST_SIZE (4 * SIZE_1MB)

#define NODE_NUM 8
#define CHAN_NUM 8

unsigned long long start[NODE_NUM + 2] = {0};
unsigned int lastHeader[NODE_NUM + 2] = {0};
unsigned long number[NODE_NUM + 2] = {0};

unsigned char srcId[CHAN_NUM] = {0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7};
unsigned char dstId[CHAN_NUM] = {0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7};
unsigned int bufSize[NODE_NUM] = {0};

unsigned short testData[NODE_NUM + 2][SIZE_1KB / 2];

static int count[NODE_NUM] = {0};

const unsigned int bfSize[7] = {0x1000000, 0x1000000, 0x1000000, 0x1000000, 0x1000000, 0x1000000, 0x1000000};

void recvTask(unsigned int node, unsigned int arg, char *buf, int size, unsigned int bufSize);

void setPthreaadAttr(int pri, pthread_attr_t *attr)
{
    struct sched_param param;

    pthread_attr_init(attr);

    pthread_attr_setschedpolicy(attr, SCHED_FIFO);

    param.sched_priority = pri;
    pthread_attr_setschedparam(attr, &param);

    pthread_attr_setinheritsched(attr, PTHREAD_EXPLICIT_SCHED);
}

struct testInf
{
    db_prot *db;
    //    LY_RNGBUF_T *rng;
};

// static TEST_RNGBUF_T *rng4Copy;
//  unsigned int *buf;

unsigned int tickGet()
{
    struct timeval tv = {0};

    if (gettimeofday(&tv, NULL))
    {
        printf("get tick err\r\n");
        return 0;
    }

    return (unsigned int)(tv.tv_sec * 1000 * 1000 + tv.tv_usec);
}

void *dataHandleThread(int *nodeNum)
{
    int i = 0;
    int node = *nodeNum;

 #if 0
    struct sched_param param={
            .sched_priority=30 //最高实时优先级(1-99)
    };
    //设置当前进程优先级为99
    if(sched_setscheduler(0,SCHED_FIFO,&param) == -1){
            printf("sched_setscheduler failed\n");
    }

#endif

    printf("lingya channel num:%d\n", node);

    int dbCnt, dbVal;
    int buf_size = 1 * SIZE_1MB;
    char *buf;

    buf = malloc(sizeof(char) * buf_size);
    if (buf == NULL)
    {
        printf("%s %d ERR:    malloc buf failed\n", __FUNCTION__, __LINE__);
        return NULL;
    }

    enDataTrans(node, 1);

    printf("node:%d ", node);
    printf("test val:%x ", testFunc(node));
    printf("srio addr:0x%08x\n", pcieRdReg(DATA_XFER_BASE + NODE_ADDR(node) + TX_SRIO_ADDR));

    int policy;
    struct sched_param param;
    pthread_getschedparam(pthread_self(), &policy, &param);
    printf("@@@@ CHAN:%d PRIORITY:%d SCHED:%s\n\n", node, param.sched_priority, (policy == SCHED_FIFO)?"SCHED_FIFO":
                                                                                 (policy == SCHED_RR)?"SCHED_RR":
                                                                                (policy == SCHED_OTHER)?"SCHED_OTHER":"NONE");

    unsigned long last = 0;
    unsigned long now = 0;

    unsigned long start = 0;
    unsigned long end = 0;
    while (1)
    {
//         pthread_getschedparam(pthread_self(), &policy, &param);
//         printf("@@@@ CHAN:%d PRIORITY:%d\n\n", node, param.sched_priority);

        now = tickGet();
        start = tickGet();
        dbCnt = getDbCount(node);

        if (dbCnt)
        {
            //                    printf("chan:%d dbCnt:%d ", node, dbCnt);
        }

        if (!dbCnt)
        {
           // continue;
        }
       // start = tickGet();
      //  now = tickGet();
        if((now - last) > 100)    // 如果超过1ms打印出来
        {
            printf(":%d %d\n", node, now - last);
        }
        last = now;

        continue;

        for (i = 0; i < dbCnt; i++)
        {

            dbVal = getDbVal(node);
            //                    printf("dbval:0x%08x\n", dbVal);

            recvTask(node, dbVal, buf, buf_size, bfSize[node]);
            finishTxOnePkg(node);
        }

        end = tickGet();

//        usleep(2 * 1000);
    }
}

void recvTask(unsigned int node, unsigned int arg, char *buf, int size, unsigned int buffferSize)
{
    int index, offset;
    unsigned char *temp;

    unsigned long long end = 0;

    unsigned int data = 0;
    unsigned int *ptr = NULL, *laststr;
    int len = size / 4;
    int errCount = 0, i;

    db_prot *dbVal;
    dbVal = (db_prot *)&arg;

    index = dbVal->bit.majChannel;
    temp = (unsigned char *)getInbVirtAddr(index);

    offset = dbVal->bit.bufIndex * buffferSize;

//    printf("[DBG %s]     CHAN:%d    INDEX:%d    BUFINDEX:%d    OFFSET:%x\n", __FUNCTION__, \
//           node, index, dbVal->bit.bufIndex, offset);
    unsigned long startCpy, endCpy;
   // startCpy = tickGet();
    memcpy(buf, (unsigned int *)(temp + offset), size);
   // endCpy = tickGet();

//    printf("%dus\n", endCpy - startCpy);

    if (number[node] == 0)
    {
        start[node] = tickGet();
    }
#if 1
    {
        ptr = (unsigned int *)buf;

//#define CHECK
#ifdef CHECK
        if (!lastHeader[node])
        {
            lastHeader[node] = *ptr;
        }
        else
        {
            if (lastHeader[node] + 1 != *ptr)
            {
                printf("INFO:    chan:%d recv data err    last:%08x    now:%08x\n", node, lastHeader[node], *ptr);
            }
            lastHeader[node] = *ptr;
        }
#endif
    }
#endif
}

void main(int argc, char **argv)
{
    int fd, cnt = 0;
    int index, i, ret;
    int channel;
    unsigned char modouleId, chanId[CHAN_NUM];


    int dbVal;
    //    threadPool_t *pool;
    struct testInf *test;

    pthread_t pid[32];

    int flag = atoi(argv[1]);
    int mode = atoi(argv[2]);

    struct sched_param param={
            .sched_priority=85 //最高实时优先级(1-99)
    };
    //设置当前进程优先级为99
    if(sched_setscheduler(0,SCHED_FIFO,&param) == -1){
            printf("sched_setscheduler failed\n");
    }



    // 1. init p2s module
    fd = initP2s();
    if (!fd)
    {
        printf("ERR:    fd is wrong\n");
        return;
    }

    if (flag)
    {
        p2s_pcieRequstIdSet(0x300);

        for (i = 0; i < CHAN_NUM; i++)
        {
            channel = i;
            chanId[i] = i;
            initChannel(channel, chanId[i]);
        }
    }

#if 1
    initFpgaInbRegs(CHAN_NUM, chanId);
#endif

    unsigned long timeInterval = atoi(argv[3]);
    unsigned int pkgNum = atoi(argv[4]);

    int startNode = atoi(argv[5]);
    int endNode = atoi(argv[6]);
    int cpuCore = atoi(argv[7]);

    unsigned int node[NODE_NUM];

    for (i = 0; i < NODE_NUM; i++)
    {
        node[i] = i;
    }

    showInbound();

    int nodeNum = NODE_NUM - 1;

#if 1
    for(i = 0; i < nodeNum; i++){
//        if(i == 4 || i == 5){
//            bufSize[i] = setDataBufferCount(node[i], 4);
//            continue;
//        }

            bufSize[i] = setDataBufferCount(node[i], 8);
    }
#endif

    cpu_set_t cpuset;

    for (i = startNode; i < endNode; i++)
    {
        // 定义线程属性对象
            pthread_attr_t attr;
            struct sched_param param;
            // 1.对线程属性对象进行初始化
            pthread_attr_init(&attr);

            // 2.初始化之后才可以获取线程属性对象中的继承调度属性
            int inheritsched;
            pthread_attr_getinheritsched(&attr, &inheritsched);

            // 表达式成立，说明默认的线程属性对象中的继承调度属性的值：继承
            if (inheritsched == PTHREAD_INHERIT_SCHED)
            {
                printf("INHERIT\n");
            }
            else
            {
                printf("EXPLICIT\n");
            }

            // 3.修改线程属性对象中的继承调度属性：不继承
           pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);

            // 4.修改线程属性对象的调度策略为：先到先服务 SCHED_FIFO
            pthread_attr_setschedpolicy(&attr, SCHED_FIFO);

            param.sched_priority = 30;
                ret = pthread_attr_setschedparam(&attr, &param);
                if (ret != 0) {
                    fprintf(stderr, "设置优先级失败: %d\n", ret);
                    pthread_attr_destroy(&attr);
                    return 1;
                }

        CPU_ZERO(&cpuset);

        initDataXRegs(node[i], mode, srcId[i], dstId[i], timeInterval, pkgNum);

        printf("lingya create pthead:%d\n", i);

        if (pthread_create(&pid[i],&attr, dataHandleThread, &node[i]) != 0)
        {
            printf("ERR:    no.%d pthread create failed\n", i);
            return NULL;
        }

        CPU_SET((1 + i * 8) % get_nprocs(), &cpuset); // 轮询分配CPU核心

        if (pthread_setaffinity_np(pid[i], sizeof(cpu_set_t), &cpuset))
        {
            perror("pthread_setaffinity_np");
        }
    }

//    pthread_join(pid[0], NULL);  // 等待子线程


    while (1)
    {
        sleep(1); // 1s
    };
}
