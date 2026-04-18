#include "ProgmaPro.h"
#include "p2sFunc.h"
#include "swiApi.h"

/****************************************** 测试函数 *******************************************/
void main(int argc, char **argv)
{
    int i = 0;
    int channel = atoi(argv[1]);
    pthread_t tid;

    initP2s();

    initChannel();
    initRioIdL(channel, channel, 0x10, 0x0);

#if 0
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
#endif
}

