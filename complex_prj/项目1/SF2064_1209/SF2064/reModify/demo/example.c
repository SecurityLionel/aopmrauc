/* @门铃协议：门铃值用户自定义
 *
 * @brief: 底层驱动申请了8片256MB的DDR内存空间来存储解调板和采集板NWrite的数据，8片内存空间的索引号index:0～7, 建议和通道号channel: 0～7一一对应。
 *         每一片DDR内存空间支持划分为若干片的buffer，满足1）count * bufferSize <= 256MB；2）bufferSize4字节对齐; 3）调用
 *         解析门铃得到DDR内存的索引号index和buffer编号，拷贝源地址 = getInbVirtAddr(index) + buffer编号 x bufferSize。
 */

/* 头文件 */
#include "dataTrans.h"
#include "p2sDevInfo.h"
#include "p2sFunc.h"

/* @name: boardInitialize
 * @mode: 0 - test mode; 1 - regular mode(external data source)
 * @cjBufCnt: cj board. buffer count
 * @jtBufCnt: jt board. buffer count
 * @flag: 0 - dont init ibound; 1 - init inbound
 */
extern void boardInitialize(int mode, int cjBufCnt, int jtBufCnt, unsigned char flag);

/* @brief: 使能指定通道传输功能
 * @chan: 通道号0～6
 * @en  : 0关闭。1使能
 */
extern void enDataTrans(unsigned int chan, unsigned int en);

/* @brief: 获取指定通道的buffer大小
 * @chan: 通道号0～6
 * @返回值  : 0关闭。1使能
 */
extern unsigned int getBufferSize(unsigned int chan);

/* @brief: 告知底层取走了一个门铃
 * @chan: 通道号0～6
 * @返回值: 无
 */
extern void finishTxOnePkg(unsigned int chan);

/* @brief: 获取当前通道的门铃个数
 * @chan: 通道号0～6
 * @返回值: 当前通道的中门铃个数
 */
extern unsigned int getDbCount(unsigned int chan);

/* @brief: 获取当前通道的门铃值
 * @chan: 通道号0～6
 * @返回值: 当前通道的门铃值
 */
extern unsigned int getDbVal(unsigned int chan);

/******************************************** 测试demo ****************************************/

/* 例: 拷贝数据大小1MB */
#define SIZE_1MB (1024 * 1024)

unsigned long long start[NODE_NUM + 2] = {0};
unsigned int lastHeader[NODE_NUM + 2] = {0};
unsigned long number[NODE_NUM + 2] = {0};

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

/* 测试接口
 * @dbVal:      门铃值
 * @buf:        拷贝数据的目的地址
 * @cpSize:     拷贝数据大小
 * @bufferSize: 板卡对应的缓存区大小
 */
void recvTask(unsigned int node, unsigned int arg, unsigned char *buf, int cpSize, int bufferSize)
{
    /* ddrIndex: ddr内存的编号. 0~6
     * bufIndex: buffer编号.
     * offset:   ddr内存偏移量
     */
    int ddrIndex, bufIndex, offset; // index:
    unsigned char *rdAddr;
//    unsigned char *buf;
    db_prot *dbVal;

    unsigned long long end = 0;
    unsigned int *ptr = NULL;

    dbVal = (db_prot *)&arg;

    // 1. 由门铃解析index，获取指定编号的ddr内存首地址
    ddrIndex = dbVal->bit.majChannel;
    bufIndex = dbVal->bit.bufIndex;
    
//    printf("[DBG %s]    node:%d ddrIndex:%d bufIndex:%d\n", __FUNCTION__, node, ddrIndex, bufIndex);
    if(ddrIndex > 7){
	    return;
    }
    rdAddr = (unsigned char *)getInbVirtAddr(ddrIndex);

    // 2. 计算偏移地址
    offset = bufIndex * bufferSize;

//    printf("[DBG %s]   node:%d  ddrIndex:%x  bufIndex:%d  offset:0x%x\n", __FUNCTION__, node, ddrIndex, bufIndex, offset);

    // 3. 拷贝数据
    memcpy(buf, (unsigned int *)(rdAddr + offset), cpSize);

    /************************************** 数据校验 *********************** */
    if (node == 4 || node == 5)
    {
        // cai ji
        if (dbVal->bit.srcId % 2)
        { // cai ji v7B
            node += 3;
        }
    }

    if (number[node] == 0)
    {
        start[node] = tickGet();
    }

    {
        ptr = (unsigned int *)buf;

#define CHECK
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
        number[node]++;

#if 1
        end = tickGet();
        if ((end - start[node]) > 1000000)
        {
            printf("DBG:     node:%d    %.2fp/s\n", node, (float)(number[node] / ((end - start[node]) / 1000000)));
            number[node] = 0;
        }
#endif
    }
}

#if 1
void *dataHandleThread(int nodeNum)
{
    int policy;
    struct sched_param param;
    pthread_getschedparam(pthread_self(), &policy, &param);
    printf("@@@@ CHAN-CPU:%d-%d PRIORITY:%d SCHED:%s\n\n", nodeNum, sched_getcpu(), param.sched_priority, (policy == SCHED_FIFO)?"SCHED_FIFO":
                                                                                     (policy == SCHED_RR)?"SCHED_RR":
                                                                                    (policy == SCHED_OTHER)?"SCHED_OTHER":"NONE");

    while(1){
        sleep(1);
    }
}
#else
/* 说明：开启指定节点的门铃队列，任务轮询门铃队列，门铃计数不为0则取出门铃寻址inb缓存区，拷贝固定长度16MB报文到buf中
 * 参数：nodeNum: 通道号; int *类型；*nodeNum取值0~6，节点号0～3和6对应解调板，4和5对应采集板
 */
void *dataHandleThread(int *nodeNum)
{
    int i = 0;
    int node = *nodeNum;
    int dbCnt, dbVal;

//    int cpSize = 8 * SIZE_1MB;
    int cpSize = 2 * SIZE_1MB;

    int nodeIndex = *nodeNum;

    // 0. 获取指定节点的buffer大小
    int bufferSize = getBufferSize(node);

    unsigned char *buf;

    buf = malloc(sizeof(char) * cpSize);
    if (buf == NULL)
    {
        printf("%s %d ERR:    malloc buf failed\n", __FUNCTION__, __LINE__);
        return NULL;
    }

    // 1. 使能各个节点的门铃队列
    enDataTrans(node, 1);

    // 2. 获取当前线程的优先级核调度策略
    int policy;
    struct sched_param param;
    pthread_getschedparam(pthread_self(), &policy, &param);
    printf("@@@@ CHAN:%d PRIORITY:%d SCHED:%s\n\n", node, param.sched_priority, (policy == SCHED_FIFO)?"SCHED_FIFO":
                                                                                     (policy == SCHED_RR)?"SCHED_RR":
                                                                                    (policy == SCHED_OTHER)?"SCHED_OTHER":"NONE");


    while (1)
    {
        // 2.1 获取门铃计数
        dbCnt = getDbCount(node);

        // 2.2 门铃计数为0, 跳过
        if (!dbCnt)
        {
            usleep(1000);
            continue;
        }

        // 2.3 轮询到多少门铃，一次处理完
        for (i = 0; i < dbCnt; i++)
        {
            // 2.4 获取门铃值
            dbVal = getDbVal(node);

//            printf("[DBG %s]    chan%d dbval:%08x\n", __FUNCTION__, node, dbVal);
            // 2.5 解析门铃，从缓存区拷贝指定长度copySize数据到buf中
            recvTask(node, dbVal, buf, cpSize, bufferSize);

            finishTxOnePkg(node);
        }

        //                usleep(2 * 1000);
    }
}
#endif

void main(int argc, char **argv)
{
    int i, ret;
    pthread_t pid[64];

    int flag = atoi(argv[1]);
    int jtBufCnt = atoi(argv[2]); // 解调板缓存区数量
    int cjBufCnt = atoi(argv[3]); // 采集板缓存区数量

    // 例: 正常模式，每个采集板4片64MB缓存cjBufCnt = 4， 每个解调板8片32MB缓存jtBufCnt = 8
    int mode = 0;
    boardInitialize(mode, cjBufCnt, jtBufCnt, flag);

    cpu_set_t cpuset;

    int nodeNo[64] = {0};

    for (i = 0; i < 56; i++)
    {
        nodeNo[i] = i;
    }

//	// 设置进程的优先级
//	struct sched_param param={
//		    .sched_priority = 85 //最高实时优先级(1-99)
//	};
//	//设置当前进程优先级为99
//	if(sched_setscheduler(0,SCHED_FIFO,&param) == -1){
//		    printf("sched_setscheduler failed\n");
//	}

    for (i = 0; i < 56; i++)
    {
        // 定义线程属性对象
        pthread_attr_t attr;
        struct sched_param param;
        // 1.对线程属性对象进行初始化
        pthread_attr_init(&attr);

        if(i < 64){
            if(i % 8 == 0){
                i+=2;
            }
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

            param.sched_priority = 80;
            ret = pthread_attr_setschedparam(&attr, &param);
            if (ret != 0) {
                fprintf(stderr, "设置优先级失败: %d\n", ret);
                pthread_attr_destroy(&attr);
                return 1;
            }

            CPU_ZERO(&cpuset);
            printf("lingya create pthead:%d\n", i);

            if (pthread_create(&pid[i], &attr, dataHandleThread, i) != 0)
            {
                printf("ERR:    no.%d pthread create failed\n", i);
                return NULL;
            }

            CPU_SET((1 + 1 * (i - 1)) % get_nprocs(), &cpuset); // 轮询分配CPU核心

            printf("node:%d cpu_no:%d \n", nodeNo[i], i);

    #if 1
            if (pthread_setaffinity_np(pid[i], sizeof(cpu_set_t), &cpuset))
            {
                perror("pthread_setaffinity_np");
            }
    #endif
        }else{
            if (pthread_create(&pid[i],NULL, dataHandleThread, &nodeNo[i]) != 0){
                printf("ERR:    no.%d pthread create failed\n", i);
                return NULL;
            }
        }
    }

//    sleep(4);

    showInbound();

    while (1)
    {
        sleep(1); // 1s
    };
}
