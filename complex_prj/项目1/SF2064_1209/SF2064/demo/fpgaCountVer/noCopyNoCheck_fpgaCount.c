#include "p2sFunc.h"
//#include "thread_pool.h"
//#include "ring_buffer.h"
#include "dataTrans.h"

#define SIZE_1MB           (1024 * 1024)
#define DB_SIZE            4

#define TEST_SIZE          (4 * SIZE_1MB)

#define NODE_NUM  8
#define CHAN_NUM  8

unsigned long long start[NODE_NUM] = {0};
unsigned int       lastHeader[NODE_NUM + 2] = {0};
unsigned long      number[NODE_NUM] = {0};

unsigned char srcId[CHAN_NUM] = {0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7};
unsigned char dstId[CHAN_NUM] = {0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7};
unsigned int  bufSize[NODE_NUM]  = {0};

static int count[NODE_NUM] = {0};

void recvTask(unsigned int node, unsigned int arg, char *buf, int size, unsigned int bufSize);

struct testInf{
    db_prot *db;
//    LY_RNGBUF_T *rng;
};

//static TEST_RNGBUF_T *rng4Copy;
// unsigned int *buf;

unsigned int tickGet()
{
        struct timeval tv = {0};

        if(gettimeofday(&tv, NULL)){
            printf("get tick err\r\n");
            return 0;
        }

        return (unsigned int)(tv.tv_sec * 1000 * 1000 + tv.tv_usec);
}

void *dataHandleThread(int *nodeNum)
{
	int i = 0;
        int  node = *nodeNum;

        printf("lingya channel num:%d\n", node);

	int dbCnt, dbVal;
        int buf_size = 1 * SIZE_1MB;
        char *buf;

	buf = malloc(sizeof(char) * buf_size);
        if(buf == NULL){
            printf("%s %d ERR:    malloc buf failed\n", __FUNCTION__, __LINE__);
            return NULL;
        }

        enDataTrans(node, 1);

        printf("node:%d ", node);
        printf("test val:%x ", testFunc(node));
        printf("srio addr:0x%08x\n", pcieRdReg(DATA_XFER_BASE + NODE_ADDR(node) + TX_SRIO_ADDR));

        printf("DBG:    %d cpSize:%x bufSize:%x\n", node, buf_size, bufSize[node]);

        while(1){
                dbCnt = getDbCount(node);
          
                if(dbCnt){
//                    printf("chan:%d dbCnt:%d ", node, dbCnt);
                }

                if(!dbCnt){
			continue;
		}

                for(i = 0; i < dbCnt; i++){
                    dbVal = getDbVal(node);
//                    printf("dbval:0x%08x\n", dbVal);

//                    recvTask(node, dbVal, buf, buf_size, bufSize[node]);
                    finishTxOnePkg(node);
                }

//		usleep(2 * 1000);
	}
}

void recvTask(unsigned int node, unsigned int arg, char *buf, int size, unsigned int bufSize)
{
    int index, offset;
    unsigned char *temp;

    unsigned long long end = 0;

    unsigned int data = 0;
    unsigned int *ptr = NULL;
    int len = size / 4;
    int errCount = 0;

#if 0
    unsigned int dbVal;
    unsigned char *addr;

    dbVal = arg;
    printf("db:%x\n", dbVal);
    addr = getRdAddr(dbVal, bufSize);

    printf("%s %d %lx, %08x\n", __FUNCTION__, __LINE__, addr, size);
    memcpy(buf, (unsigned int *)addr, size);
#else
    db_prot *dbVal;
    dbVal = (db_prot *)&arg;

//    printf("major channel:%x buffer index:%x\n", dbVal->bit.majChannel, dbVal->bit.bufIndex);

    index = dbVal->bit.majChannel;
    temp = (unsigned char *)getInbVirtAddr(index);

    offset = dbVal->bit.bufIndex * bufSize;

    usleep(2);

    memcpy(buf, (unsigned int *)(temp + offset), size);
#endif

    if(dbVal->bit.srcId % 2){    // cai ji v7B
        node += 3;
    }

    if(number[node] == 0){
        start[node] = tickGet();
    }
#if 1
    {
        ptr = (unsigned int *)buf;

#define CHECK
#ifdef CHECK
        if(!lastHeader[node]){
            lastHeader[node] = *ptr;
        }else{
            if(lastHeader[node] + 1 != *ptr){
                printf("INFO:    node:%d    recv data err    last:%08x    now:%08x\n", node, lastHeader[node], *ptr);
            }
            lastHeader[node] = *ptr;
        }
#endif
        number[node]++;

        end = tickGet();
        if((end - start[node]) / 1000000){
            printf("DBG:     node:%d    %.2fp/s\n", node, (float)(number[node] / ((end -start[node]) / 1000000)));
            number[node] = 0;
        }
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

    // 1. init p2s module
    fd = initP2s();
    if(!fd){
        printf("ERR:    fd is wrong\n");
        return ;
    }

    if(flag){
        p2s_pcieRequstIdSet(0x300);

        for(i = 0; i < CHAN_NUM; i++){
            channel = i;
            chanId[i]  = i;
            initChannel(channel, chanId[i]);
        }
    }

#if 0
    for(i = 0; i < NODE_NUM; i++){
        index     = i;
        modouleId = chanId[i];

        if(getInbAddr(index) == 0){
            continue;
        }else{
            if(!flag){
                continue;
            }

            if(p2sRioInboundInit(index) == 0){
                printf("ERR:    get NO.%d init p2s inbound register FAILED\n\n", index);
            }else{
                mapInb2Srio(index, modouleId);
            }
        }
    }
#else
    initFpgaInbRegs(CHAN_NUM, chanId);
#endif

    unsigned long timeInterval;
    unsigned int pkgNum;
    unsigned int node[NODE_NUM];

    timeInterval = atoi(argv[3]);
    pkgNum       = atoi(argv[4]);

    for(i = 0 ; i < NODE_NUM; i++)
    {
         node[i] = i;
    }

    printf("ddddd\n");
    showInbound();

    int nodeNum = NODE_NUM - 1;
    for(i = 0; i < nodeNum; i++)
    {
//        bufSize[i] = setDataBufferCount(node[i], 2);
        if(i == 4 || i == 5){
            bufSize[i] = setDataBufferCount(node[i], 4);
        }else {
            bufSize[i] = setDataBufferCount(node[i], 8);
        }

        initDataXRegs(node[i], mode, srcId[i], dstId[i], timeInterval, pkgNum);

        printf("lingya create pthead:%d\n",i);

        if(pthread_create(&pid[i], NULL, dataHandleThread, &node[i]) != 0){
            printf("ERR:    no.%d pthread create failed\n", i);
            return NULL;
        }
    }

    while(1){
            sleep(1);    // 1s
    };

}
