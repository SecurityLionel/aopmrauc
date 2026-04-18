#include "ProgmaPro.h"
#include "p2sFunc.h"
#include "swiApi.h"

extern struct rioidMap_s rioidMap[8];

/****************************************** 测试函数 *******************************************/
void main(int argc, char **argv)
{
    int i = 0, rstCnt = 0;
    int chan = atoi(argv[1]);
    int dstId = atoi(argv[2]);
    pthread_t tid;
    char *data = malloc(sizeof(char) * 0x100000 * 0x20);

    for(i = 0; i < 0x2000000; i++){
        data[i] = i % 256 + 44;
    }

    //1. 初始化步骤一，打开p2s设备
    initP2s();
		
    //2. 初始化步骤二，配置FPGA裸核, 配置inbound空间, 配置p2s的8个通道号id(id 0 - 7)
    p2s_pcieRequstIdSet(0x300);
    rioInboundInit();
    
    int val, link;
    for(int channel = 0;  channel < 8; channel++){
        MAINT_RD_REG(channel, 0x22, val);
        printf("channel:%d reg0x22:%04x ", channel, val);
        // 判断CPU模块和29模块是否建链, 如果建链再继续初始化，否则结束初始化
        link = ((val >> 8) & 0x3);

        if(link == 3){
            printf("link up\n");
            initChannel(channel, channel);

            // 为每个CPU板内部的srio模块分配逻辑ID，并建立lgcId和rioId之间的映射关系
            initRioIdL(channel, channel, 0xe0|channel, 0x0);

            if(channel == 4 || channel == 5){

//                p2sRioOutputRst(chan);
//                MAINT_WR_REG(chan, 0x40, 1);
//                MAINT_WR_REG(chan, 0x40, 0);

                usleep(100 * 1000);
#if 0
                mw(chan, 0xff, 1, 0x140 + 0x20 * 0, 3);
                mw(chan, 0xff, 1, 0x140 + 0x20 * 12, 3);
                mw(chan, 0xff, 1, 0x140 + 0x20 * 16, 3);
//#else
                rioSwiPortReset(channel, 0xff, 1, 0);
                rioSwiPortReset(channel, 0xff, 1, 12);
                rioSwiPortReset(channel, 0xff, 1, 16);
#endif
                usleep(1000 * 1000);

                rioShowLinkStatus(channel);
                srioInit(chan);

                if(pthread_create(&tid, NULL, monitorSwiPortTsk, &chan) != 0){
                    printf("[ERR: %s %d]@@@@@@@@@@@@@@@@@@@pthread create failed\n", __FUNCTION__, __LINE__);
                    return ERROR;
                }
            }
        }else{
            printf("link down\n");
        }
    }

    rioShowLinkStatus(chan);

                val = 0xff;
                mr(chan, 0xff, 1, 0xe00000+4*0x40, &val);
                printf("port:%x\n", val);

                val = 0xff;
                mr(chan, 0xff, 1, 0xf2000c, &val);
                printf("port:%x\n", val);

                printf("finish RIOThread init!\n");
		printf("rioId:%02x lgcId:%02x\n", rioidMap[chan].idL2R[dstId], dstId);
		Vx7_0_RioWriteDataL(chan, dstId, 0, data, 0x100);

		memset(data, 0xff, 0x1000);
		Vx7_0_RioReadDataL(chan, dstId, 0, data, 0x100);

		printf("read data:\n");
     for(i = 0; i < 0x100; i++){
        printf("%02x ", data[i]);
	  }
		printf("\n");

                while(1){

                };
}

