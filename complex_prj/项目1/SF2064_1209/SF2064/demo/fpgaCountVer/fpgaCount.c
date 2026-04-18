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

void initTestData(void)
{
    int i, j;

    for (i = 0; i < NODE_NUM + 2; i++)
    {
        testData[i][0] = 0x7e7e;
        testData[i][1] = 0;
        for (j = 2; j < SIZE_1KB / 2; j++)
        {
            testData[i][j] = (i << 12 | j - 1);
        }
    }
}

void SendTestData(int node)
{
    int channel, dstId;

    switch (node)
    {
    case 0:
    case 1:
    case 2:
    case 3:
    case 6:
        channel = node;
        dstId = 0xc;
        break;
    case 4:
    case 5:
        channel = node;
        dstId = 0xb;
        break;
    case 7:
    case 8:
        channel = node - 3;
        dstId = 0xa;
        break;
    default:
        channel = 0xff;
        break;
    }

    if (channel == 0xff)
    {
        return;
    }

    if (testData[node][1] / 0x100)
    {
        testData[node][1] = 0;
    }
    else
    {
        testData[node][1]++;
    }

    Vx7_0_RioWriteDataL(channel, dstId, 0, testData[node], SIZE_1KB);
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

    printf("lingya channel num:%d\n", node);

    int dbCnt, dbVal;
    int buf_size = 16 * SIZE_1MB;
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
//    printf("srio addr:0x%08x\n", pcieRdReg(DATA_XFER_BASE + NODE_ADDR(node) + 0x30 * 4));

    return ;;

    while (1)
    {
        dbCnt = getDbCount(node);

        if (dbCnt)
        {
//                                printf("chan:%d dbCnt:%d ", node, dbCnt);
        }

        if (!dbCnt)
        {
//            printf("11111111111111111\n");
            continue;
        }

        for (i = 0; i < dbCnt; i++)
        {
            dbVal = getDbVal(node);
//                                printf("dbval:0x%08x\n", dbVal);

            recvTask(node, dbVal, buf, buf_size, bfSize[node]);
            finishTxOnePkg(node);
        }

        //                usleep(2 * 1000);
    }
}

void recvTask(unsigned int node, unsigned int arg, char *buf, int size, unsigned int buffferSize)
{
    int index, offset;
    unsigned char *temp;
    unsigned long long end = 0;
    unsigned int *ptr = NULL, *laststr;

    static unsigned long cpyStart;
    static unsigned long last = 0, now = 0;
    unsigned long cpyEnd;

//    if(cpyStart == 0){
//        cpyStart = tickGet();
//    }

    if(now == 0){
        return;
    }else{
        printf("[DBG %s]    INTERVAL:%dus\n", now - last);
    }

    now = tickGet();
    last = now;

    db_prot *dbVal;
    dbVal = (db_prot *)&arg;

    index = dbVal->bit.majChannel;
    temp = (unsigned char *)getInbVirtAddr(index);

    offset = dbVal->bit.bufIndex * buffferSize;

//    printf("[DBG %s]    INDEX:%d    OFFSET:%x\n", __FUNCTION__, node, offset);

//    usleep(2);


    memcpy(buf, (unsigned int *)(temp + offset), size);
//    cpyEnd = tickGet();

//    printf("[DBG %s]    CHAN:%d    SPEED:%dus\n", __FUNCTION__, node, (cpyEnd - cpyStart));

//    cpyStart = cpyEnd;
}


static unsigned int node[NODE_NUM];
void init(int flag)
{
    int i;
    int fd;
    int channel;
    unsigned char chanId[CHAN_NUM];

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

        initFpgaInbRegs(CHAN_NUM, chanId);

        for (i = 0; i < NODE_NUM; i++)
        {
            node[i] = i;
        }

        showInbound();

        int nodeNum = NODE_NUM - 1;

        for(i = 0; i < nodeNum; i++){
            if(i == 4 || i == 5){
                bufSize[i] = setDataBufferCount(node[i], 4);
                continue;
            }

                bufSize[i] = setDataBufferCount(node[i], 8);
        }
    }
}

// she zhi xian cheng you xian ji
void setPthreaadAttr(int pri, pthread_attr_t *attr)
{
    struct sched_param param;

    pthread_attr_init(attr);

    pthread_attr_setschedpolicy(attr, SCHED_FIFO);

    param.sched_priority = pri;
    pthread_attr_setschedparam(attr, &param);

    pthread_attr_setinheritsched(attr, PTHREAD_EXPLICIT_SCHED);
}

void main(int argc, char **argv)
{
    int cnt = 0;
    int index, i, ret;

    pthread_t pid[32];
    pthread_attr_t attr;

    int flag = atoi(argv[1]);
    int mode = atoi(argv[2]);
    unsigned long timeInterval = atoi(argv[3]);
    unsigned int pkgNum = atoi(argv[4]);
    int startNode = atoi(argv[5]);
    int endNode = atoi(argv[6]);
    int cpuCore = atoi(argv[7]);

    init(flag);

    cpu_set_t cpuset;

    CPU_ZERO(&cpuset);

    for (i = startNode; i < endNode; i++)
    {
        initDataXRegs(node[i], mode, srcId[i], dstId[i], timeInterval, pkgNum);

        printf("lingya create pthead:%d node:%d\n", i, node[i]);

//        setPthreaadAttr(99, &attr);

        if (pthread_create(&pid[i], NULL, dataHandleThread, &node[i]) != 0)
        {
            printf("ERR:    no.%d pthread create failed\n", i);
            return NULL;
        }

        CPU_SET((i + cpuCore) % get_nprocs(), &cpuset); // 轮询分配CPU核心

#if 0
        if (pthread_setaffinity_np(pid[i], sizeof(cpu_set_t), &cpuset))
        {
            perror("pthread_setaffinity_np");
        }
#endif
    }

    while (1)
    {
        sleep(1); // 1s
    };
}
