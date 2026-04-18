#include "ProgmaPro.h"
#include "p2sFunc.h"
#include "swiApi.h"

/****************************************** 娴嬭瘯鍑芥暟 *******************************************/
void *dbTask(void)
{
    int dbVal = 0;

    do{
        dbVal = waitDoorBell();

        printf("recv doorbell:%08x\n", dbVal);
    }while(1);
}

void main(int argc, char **argv)
{
    int i = 0, dbVal = 0, val, link;
    int channel = atoi(argv[1]);
    int pthFlag = atoi(argv[2]);
    pthread_t tid;
    
    char data[512];

    initP2s();

    if(pthFlag == 5){
        p2s_pcieRequstIdSet(0x300);
        rioInboundInit();

        initChannel(channel, channel);

        /* 设置自回环 */
        // MAINT_WR_REG(channel, 0x34, 2);
    }
    
    mr(channel, 0xff, 0, 0x60, &val);
    printf("channel %d reg60:%x ", channel, val);
    MAINT_RD_REG(channel, 0x24, val);
    printf("reg24:%x\n", channel, val);
    
    initRioIdL(channel, channel, 0x16, 0x0);

    if(pthFlag == 0){
        RioSendDoorbellL(channel, 0x16, 0xff5a);
        printf("send doorbell success!!!\n");
    }else if(pthFlag == 1){
#if 1
        pthread_create(&tid, NULL, dbTask, NULL);
        if(tid == 0){
            printf("pthread_create err\n");
            return ;
        }

        while(1){

        }
#else
        dbVal = waitDoorBell();
        printf("recv doorbell:%x\n", dbVal);
#endif
    }else if(pthFlag == 2){
        for(i = 0; i < 8; i++){
            MAINT_RD_REG(i, 0x22, val);
            printf("channel:%d link_status:%x ", i, val);

            // 判断CPU模块和29模块是否建链, 如果建链再继续初始化，否则结束初始化
            link = ((val >> 8) & 0x3);
            if(link == 3){
                    printf("link up\n");
            }else{
                    printf("link down\n");
            }
        }
    }else if(pthFlag == 3){
        for(i = 0; i < 256; i++){
            data[i] = i % 256 + 55;
        }

        Vx7_0_RioWriteDataL(channel, 0x16, 0, data, 256);
    }else if(pthFlag == 4){
        memset(data, 0xff, 512);
        Vx7_0_RioReadDataL(channel, 0x16, 0, data, 0x100);
        
        printf("nread data: \n");
        for(i = 0; i < 256; i++){
            printf("%02x ", data[i]);
        }
        printf("\n");
    }else if(pthFlag == 7){
        MAINT_WR_REG(channel, 0x24, channel);
    }
}
