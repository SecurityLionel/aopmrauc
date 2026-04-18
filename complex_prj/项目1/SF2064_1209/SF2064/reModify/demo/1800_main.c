#include "ProgmaPro.h"
#include "p2sFunc.h"
#include "swiApi.h"

/****************************************** 娴�??�?鍑芥�? *******************************************/
void main(int argc, char **argv)
{
    int i = 0, rstCnt = 0, val;
    int channel = atoi(argv[1]);
    int rstFlag = atoi(argv[2]);
    int lgcid   = atoi(argv[3]);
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
#endif

    initChannel(channel, channel);
    
    mr(channel, 0xff, 0, 0x60, &val);
    printf("channel %d id:%x\n", channel, val);
    
    initRioIdL(channel, channel, 0x16, 0x0);

#if 1
    if(rstFlag == 4){
        MAINT_WR_REG(channel, 0x40, 1);
        MAINT_WR_REG(channel, 0x40, 0);

        return;
    }else if(rstFlag == 5){
        p2sRioOutputRst(channel);
        // sleep(2);
        
        return;
    }else if(rstFlag == 6){
        val = 0;
        mr(channel, 0xff, 1, RIO_SWITCH_PORT_CTL1(0), &val);
        val |= 0x00800000;
        mw(channel, 0xff, 1, RIO_SWITCH_PORT_CTL1(0), val);

        sleep(4);
        val = 0;
        mr(channel, 0xff, 1, RIO_SWITCH_PORT_CTL1(0), &val);
        val &= ~0x00800000;
        mw(channel, 0xff, 1, RIO_SWITCH_PORT_CTL1(0), val);

        return ;
    }else if(rstFlag == 7){
        val = 0;
        mr(channel, 0xff, 1, 0xf2000c, &val);
        printf("\n1800 reg:0xf2000c val:%x\n", val);
        mw(channel, 0xff, 1, 0xf2000c, val|0x1);

        mr(channel, 0xff, 1, 0x120, &val);
        printf("\n1800 reg:0x120 val:%x\n", val);
        
        return;
    }else if(rstFlag == 8){
        // 澶嶄綅k7锛燂紵锟�??
        // mw(channel, channel, 0, 0x40, 3);

        // mw(channel, 0xff, 1, 0x140 + 0x20 * 0, 3);
        // mw(channel, 0xff, 1, 0x140 + 0x20 * 12, 3);
        // mw(channel, 0xff, 1, 0x140 + 0x20 * 16, 3);
        
        // printf("start reset\n");
        // usleep(500 * 1000);
        // printf("reset finish\n");

        rioSwiPortReset(channel, 0xff, 1, 0);
        rioSwiPortReset(channel, 0xff, 1, 12);
        rioSwiPortReset(channel, 0xff, 1, 16);
    }else if(rstFlag == 9){
        val = 0;
        mr(channel, 0xff, 1, RIO_SWITCH_ERR_STAT_CSR(0), &val);
        printf("port:0 linkstatus:%x\n", val);
        val = 0;
        mr(channel, 0xff, 1, RIO_SWITCH_ERR_STAT_CSR(4), &val);
        printf("port:4 linkstatus:%x\n", val);
        val = 0;
        mr(channel, 0xff, 1, RIO_SWITCH_ERR_STAT_CSR(12), &val);
        printf("port:12 linkstatus:%x\n", val);
        val = 0;
        mr(channel, 0xff, 1, RIO_SWITCH_ERR_STAT_CSR(16), &val);
        printf("port:16 linkstatus:%x\n", val);    
    }

    rioShowLinkStatus(channel);

    srioInit(channel);

    if(pthread_create(&tid, NULL, monitorSwiPortTsk, &channel) != 0){
        printf("[ERR: %s %d]@@@@@@@@@@@@@@@@@@@pthread create failed\n", __FUNCTION__, __LINE__);
        return ERROR;
    }

    switch(rstFlag){
    case 2:
        memset(data, 0xff, 0x2000000);
        Vx7_0_RioReadDataL(channel, lgcid, 0x0 + 0x100*lgcid, data, 0x100);

        printf("nread data: ");
        #if 0
        for(i = 0; i < 256/8; i++){
            printf("%08x ", *((unsigned long *)data + i));
        }
        #else
        for(i = 0; i < 256; i++){
            printf("%02x ", data[i]);
        }
        #endif
        printf("\n");
    break;
    case 3:
        Vx7_0_RioWriteDataL(channel, lgcid, 0x0, data, 0x100);
    break;
    default:
    break;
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

