#include "ProgmaPro.h"
#include "p2sFunc.h"
#include "swiApi.h"

/****************************************** 测试函数 *******************************************/
void main(int argc, char **argv)
{
    int i = 0;
    char *data;
    int val = 0;
    char cmd = *argv[1];
    int initFlag    = atoi(argv[2]);
    int channel     = atoi(argv[3]);

    initP2s();

    data = malloc(30 * 0x100000);
    memset(data, 0, 30 * 0x100000);

    for(i = 0; i < 30 *0x100000; i++){
	    data[i] = i % 256;
    }

    /* 加载p2s驱动后第一次运行测试函数, 需要配置*/
    if(initFlag == 0){
        p2s_pcieRequstIdSet(0x300);

        /* 配置k7近端回环 0关 2开 */
        //MAINT_WR_REG(channel, 0x34, 0);

        /* 配置inbound */
        rioInboundInit();
    }

    initChannel();

    initRioIdL(channel, channel, 0x23, 0x0);

    val = 0;
    usleep(10*1000);

    int reg = 0;

    switch(cmd){
        case 'l':
            for(i = 0; i < 8; i++){
	            MAINT_RD_REG(i, 0x22, val);
	            printf("channel:%d link_status:%x\n", i, val);
            }
        break;
        case 'w':
            Vx7_0_RioWriteDataL(channel, 0x23, 0, data, 256);
            printf("nwrite\n"); 
            //RioSendDoorbellL(channel, 0x23, 0xff5a);
        break;
        case 'r':
            Vx7_0_RioReadDataL(channel, 0x23, 0, data, 0x100);

            if(!data){
                printf("nread: data is empty\n");
            }

            printf("nread data: \n");
            for(i = 0; i < 256/8; i++){
                printf("%08x ", *((unsigned long*)data + i));
            }
            printf("\n");
        break;
	case 'k':
	    mr(channel, 0xff, 0, 0x15c, &val);
	    printf("reg:0x148 val:%x\n", val);
	break;
	case 't':
		mw(channel, channel, 0xff, 0x60, channel);
	break;
	case 'm':
	    for(i = 0; i < 18; i++){
		    reg = 0x15c + 0x20 * i;
		    mr(channel, 0xff, 1, reg, &val);
	    	    printf("port:%d reg:%x val:%16x\n", i, reg, val);
		    val = 0;
	    }
        default:
        break;
    }

    free(data);
}
