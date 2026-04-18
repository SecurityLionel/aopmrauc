#include "ProgmaPro.h"
#include "p2sFunc.h"
#include "swiApi.h"

/****************************************** 娴嬭瘯鍑芥暟 *******************************************/
void *dbTask(void)
{
    int dbVal = 0;

    do{
        dbVal = waitDoorBell();

        printf("recv doorbell:%x\n", dbVal);
    }while(1);
}

void main(int argc, char **argv)
{
    int i = 0, dbVal = 0, val;
    int channel = atoi(argv[1]);
    int pthFlag = atoi(argv[2]);
    int channelId = channel;
    pthread_t tid;
    
    char data[512];

    //1. 初始化步骤一，打开p2s设备
    initP2s();

    //2. 初始化步骤二，配置FPGA裸核, 配置inbound空间, 配置p2s的8个通道号id(id 0 - 7)
    p2s_pcieRequstIdSet(0x300);
    rioInboundInit();

    initChannel(channel, channelId);
    
    // mr(channel, 0xff, 0, 0x60, &val);
    // printf("channel %d id:%x\n", channel, val);
    
    //3. 初始化步骤二，配置FPGA裸核, 配置inbound空间, 配置p2s的8个通道号id(id 0 - 7)
    initRioIdL(channel, channelId, 0x16, 0x0);

    if(pthFlag == 0){
        RioSendDoorbellL(channelId, 0x16, 0xff5a);
        printf("send doorbell success!!!\n");
    }else if(pthFlag == 1){
        pthread_create(&tid, NULL, dbTask, NULL);
        if(tid == 0){
            printf("pthread_create err\n");
            return ;
        }

        while(1){
        }
    }else if(pthFlag == 3){
        for(i = 0; i < 256; i++){
            data[i] = i % 256 + 55;
        }

        Vx7_0_RioWriteDataL(channelId, 0x16, 0, data, 256);
    }else if(pthFlag == 4){
        memset(data, 0xff, 512);
        Vx7_0_RioReadDataL(channelId, 0x16, 0, data, 0x100);
        
        printf("nread data: \n");
        for(i = 0; i < 256; i++){
            printf("%02x ", data[i]);
        }
        printf("\n");
    }
}

