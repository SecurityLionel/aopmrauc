#include "ProgmaPro.h"
#include "p2sFunc.h"
#include "swiApi.h"

extern struct rioidMap_s rioidMap[8];

void *dbTask(void)
{
    int dbVal = 0;

    do{
        dbVal = waitDoorBell();

        printf("recv doorbell:%x\n", dbVal);
    }while(1);
}

/****************************************** 测试函数 *******************************************/
void main(int argc, char **argv)
{
    int i = 0, rstCnt = 0;
    unsigned int val;
    int link;
    int chan = atoi(argv[1]);
    int dstId = atoi(argv[2]);
    int flag = atoi(argv[3]);
    pthread_t tid;
    char *data = malloc(sizeof(char) * 0x100000 * 0xa0);

    for(i = 0; i < 0x2000000; i++){
        data[i] = i % 256 + 44;
    }

    //1. 初始化步骤一，打开p2s设备
    initP2s();

    if(flag == 0){
        p2s_pcieRequstIdSet(0x300);
        rioInboundInit();
        MAINT_RD_REG(chan, RIO_DEVICE_ID, val);
        printf("chan id:%x\n", val);
    }

    for(int channel = 0;  channel < 8; channel++){
        MAINT_RD_REG(channel, 0x22, val);
        printf("channel:%d reg0x22:%04x ", channel, val);
        // 判断CPU模块和29模块是否建链, 如果建链再继续初始化，否则结束初始化
        link = ((val >> 8) & 0x3);

        if(link == 3){
            printf("link up\n");
        }else{
            printf("link down\n");
        }
    }

    if(flag == 0){
        initChannel(chan, chan);

        // 为每个CPU板内部的srio模块分配逻辑ID，并建立lgcId和rioId之间的映射关系
        initRioIdL(chan, chan, 0xe0|chan, 0x0);
    }

    if(chan == 4 || chan == 5){
        if(flag == 1){
            p2sRioOutputRst(chan);
            usleep(100 * 1000);

            rioSwiPortReset(chan, 0xff, 1, 0);
            rioSwiPortReset(chan, 0xff, 1, 12);
            rioSwiPortReset(chan, 0xff, 1, 16);
            usleep(100 * 1000);

            p2s_pcieRequstIdSet(0x300);
            rioInboundInit();
            usleep(100 * 1000);

            initChannel(chan, chan);

            // 为每个CPU板内部的srio模块分配逻辑ID，并建立lgcId和rioId之间的映射关系
            initRioIdL(chan, chan, 0xe0|chan, 0x0);
        }
        if(flag == 3){
            rioShowLinkStatus(chan);
            srioInit(chan);

//            if(pthread_create(&tid, NULL, monitorSwiPortTsk, &chan) != 0){
//                printf("[ERR: %s %d]@@@@@@@@@@@@@@@@@@@pthread create failed\n", __FUNCTION__, __LINE__);
//                return ERROR;
//            }
        }
        if(flag == 4){
            rioShowLinkStatus(chan);
        }
    }

    if(flag == 2){
        rioSwiSerdesShow(chan, 0xff, 1);
        rioSwiSerdesCheck(chan, 0xff, 1, 1);
    }

    if(flag == 8){
//                mw(chan, 0xff, 1, 0xe00000+4*dstId, 0);
                val = 0xff;
                mr(chan, 0xff, 1, 0xe00000+4*dstId, &val);
                printf("reg0xe00000:%x\n", val);

                val = 0xff;
                mr(chan, 0xff, 1, 0xf2000c, &val);
                printf("reg0xf2000c:%x\n", val);
//                mw(chan, 0xff, 1, 0xf2000c, 0x2001);

                printf("finish RIOThread init!\n");
//                printf("rioId:%02x lgcId:%02x\n", rioidMap[chan].idL2R[dstId], dstId);
        }
    if(flag == 3){
        Vx7_0_RioWriteDataL(chan, dstId, 0x0, data, 0x200);

        memset(data, 0xff, 0x1000);
        Vx7_0_RioReadDataL(chan, dstId, 0x0, data, 0x200);

        printf("read data:\n");
        for(i = 0; i < 0x220; i++){
            printf("%02x ", data[i]);
        }
        printf("\n");
    }

    if(flag == 3){
        while(1){

        };
    }

    if(flag == 7){
        printf("send v7\n");
        initRioIdL(chan, 0xC, 0xe0|chan, 0x0);
        Vx7_0_RioWriteDataL(chan, 0xe0|chan, 0x80000000, data, 0x4000);
    }

    if(flag == 8){
        printf("send v7 doorbell\n");
        unsigned char chipId = 0xE;
        initRioIdL(chan, 0xD, chan<<4|chipId, 0x0);

        RioSendDoorbellL(chan, chan<<4|chipId, 0x1234);
        printf("node %x send doorbell success!!!\n", chan<<4|chipId);
    }

    if(flag == 9){
        pthread_t tid;
        pthread_create(&tid, NULL, dbTask, NULL);
        if(tid == 0){
            printf("pthread_create err\n");
            return ;
        }

        while(1){
        }
    }

    if(flag == 10){
        int len = 0x10;
        memset(data, 0, 0x1000);
        catchInbData(0x100, data, len);

        printf("inb data:\n");
        for(i = 0; i < len; i++){
            printf("%02x ", data[i]);
        }
        printf("\n");
    }

    if(flag == 11){
        mw(chan, 0xff, 1, 0x15c + 0x20 * 0, 0xc0600001);
    }
}

