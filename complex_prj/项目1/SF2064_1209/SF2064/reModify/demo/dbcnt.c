#include "p2sFunc.h"
#include "dataTrans.h"

#if 1
void main(int argc, unsigned char **argv)
{
    int prtFlag = 1;
    struct ly_p2s_inf *p2s;
    data_inf_t *data;
    int chan = atoi(argv[1]);
    int en = atoi(argv[2]);
    int flag = atoi(argv[3]);	
    unsigned int dbFpgaCnt = 0;

    double rate = 0.0;

    p2s = malloc(sizeof(struct ly_p2s_inf));
    if(p2s == NULL){
        printf("err\n");
        return;
    }

    data = (data_inf_t *)malloc(sizeof(data_inf_t));
    if(data == NULL){
        printf("ERR:    malloc data_inf_t failed\n");
        return ;
    }

    // 1. init p2s module
    initP2s();

    getMsiCount(p2s);

//    printf("sem count:%d    msi intr count:%d\n", p2s->offset, p2s->val);

    getStatusRegVal(chan, data);
    dbFpgaCnt = getFpgaDbCount(chan);
    rate = (double)(data->rate) / (1024 * 1024);
    printf("node:%d    RATE:%d-%.4lfMB/s    USR_BUF_FULL:%d    PER_SEC_DBCNT:%d\n", chan, data->rate, rate, data->bufFull, dbFpgaCnt);

    enDataTrans(chan, en);

    if(flag){
        clearSts(chan);
    }
}
#else 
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

void main(int argc, unsigned char **argv)
{
    int node = atoi(argv[1]);

    // 门铃统计
    unsigned long startDb = 0, endDb = 0;
    unsigned int dbFpgaCnt = 0;
    unsigned int diffTime = 0;
    static unsigned int cpuRecvCnt = 0;

    initP2s();

    while (1)
    {
        if (startDb == 0)
        {
            startDb = tickGet();
        }

        endDb = tickGet();
        diffTime = endDb - startDb;
        if (diffTime >= 5 * 1000 * 1000)
        {
            startDb = 0;
            dbFpgaCnt = getFpgaDbCount(node);
            printf("[DBG %s]    CHAN:%d    FPGA_DBCNT:%d/s %d \n", __FUNCTION__, node, dbFpgaCnt / (diffTime * 1000 * 1000), dbFpgaCnt);
        }

        usleep(500 * 1000);
    }
}
#endif
