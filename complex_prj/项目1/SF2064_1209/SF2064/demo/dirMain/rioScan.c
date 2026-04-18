#include "ProgmaPro.h"
#include "p2sFunc.h"
#include "swiApi.h"

/****************************************** 测试函数 *******************************************/
void main(int argc, char **argv)
{
    int i = 0, rstCnt = 0, val;
    int channel = atoi(argv[1]);
    int rstFlag = atoi(argv[2]);
    pthread_t tid;
    char *data = malloc(sizeof(char) * 0x100000 * 0x20);

    for(i = 0; i < 0x2000000; i++){
        data[i] = i % 256 + 44;
    }

    initP2s();

    p2s_pcieRequstIdSet(0x300);
    rioInboundInit();

// #define DBG_0512

#ifdef DBG_0512
    for(i = 0; i < 2; i++){
        if(mw(channel, 0xff, 0, 0x60, (channel<<16|channel)) == ERROR){
		    printf("channel:%d init failed\n", channel);
	    }else{
            printf("channel:%d init ok\n", channel);
            break;
        }
    }
#else
    initChannel(channel, channel);
#endif

#ifdef DBG_0512
    for(i = 0; i < 1; i++){
        if(mr(channel, 0xff, 0, 0x60, &val) == ERROR){

        }else{
            break;
        }
    }
#endif

    printf("channel %d id:%x\n", channel, val);
    initRioIdL(channel, channel, 0x10, 0x0);

#if 1
    srioInit(channel);

    if(pthread_create(&tid, NULL, monitorSwiPortTsk, &channel) != 0){
		printf("[ERR: %s %d]@@@@@@@@@@@@@@@@@@@pthread create failed\n", __FUNCTION__, __LINE__);
		return ERROR;
    }

    while(1){
    }
#else
    rioCheckLocalPort(channel);

    rioSwiPortEnable(channel, 0xff, 1, 4);
    rioSwiSetRoute_D(channel, 0xff, 1, channel, 4);

    int val;

    mr(channel, 0x5, 2, 0x60, &val);
    printf("val:%x\n", val);

    rioSwiSetRoute_D(channel, 0xff, 1, channel, 0xDF);

    val = 0;
    mr(channel, 0x5, 2, 0x60, &val);
    printf("val:%x\n", val);

    rioSwiSetRoute_D(channel, 0xff, 1, channel, 4);
    mr(channel, 0x5, 2, 0x60, &val);
    printf("val:%x\n", val);
#endif
}

