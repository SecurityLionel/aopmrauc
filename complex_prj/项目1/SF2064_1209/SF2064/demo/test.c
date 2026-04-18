//#include "ProgmaPro.h"
#include "p2sFunc.h"
#include "swiApi.h"

//extern struct rioidMap_s rioidMap[8];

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
    int mode = *argv[1];
    int chan = atoi(argv[2]);
    int flag = atoi(argv[3]);
    int dstId = atoi(argv[4]);
    int offset = atoi(argv[5]);
    int len = atoi(argv[6]);
    unsigned long ldata = atol(argv[7]);
    double temp;
    char chipId = 0xf;
    unsigned int lgcId, rioId;
    pthread_t tid;

    /* nwrite时发送的数据 */
    char *data = malloc(sizeof(char) * 0x8000000);

#if 0
    for(i = 0; i < 0x2000000; i++){
        data[i] = i % 256 + 44;
    }
#endif

    //1. 初始化步骤一，打开p2s设备
    initP2s();

    //2. 请求FPGA裸核
    p2s_pcieRequstIdSet(0x300);

//    //3. 初始化inbound空间
//    rioInboundInit();

    int c = 0;

//    for(; c < 7; c++){
//        MAINT_RD_REG(c, 0x22, val);
//        printf("channel:%d reg0x22:%04x \n", c, val);
//    }

//    return;

    if(mode == 'k'){
        getK7Version();
    }
    else if(mode == 'c'){
        /* 采集板测试 */

        // 4. 判断CPU模块和采集模块(通道4核通道5)是否建链, 如果建链再继续初始化，否则结束初始化
        MAINT_RD_REG(chan, 0x22, val);
        printf("channel:%d reg0x22:%04x ", chan, val);

        link = ((val >> 8) & 0x3);

        if(link == 3){
            printf("link up\n");

            // 4.1 为每个CPU板内部的srio模块分配rioId
            initChannel(chan, chan);

            // 4.2 为每个CPU板内部的srio模块分配逻辑ID，并建立lgcId和rioId之间的映射关系
            lgcId = 0xc0|chan;
            initRioIdL(chan, chan, lgcId, 0x0);    //给通道4和通道5分配lgcId

            // 4.3 查看1800交换芯片各个端口link状态
            rioShowLinkStatus(chan);

            // 4.4 执行扫链操作
            srioInit(chan);

            // 4.5 开启链路维护任务.!!!!!!!!!需要注意的是, 如果v7有更新复位了1800，需要复位cpu模块的ip核和1800端口及对端设备. 同时重新执行完整的的初始化流程
//            if(pthread_create(&tid, NULL, monitorSwiPortTsk, &chan) != 0){
//                printf("[ERR: %s %d]@@@@@@@@@@@@@@@@@@@pthread create failed\n", __FUNCTION__, __LINE__);
//                return ERROR;
//            }
            /******************* 采集模块初始化流程结束 *******************/

            switch(flag){
            case 0:
                // 发送nwrite
                Vx7_0_RioWriteDataL(chan, dstId, offset, &ldata, len);
                break;
            case 1:
                // 发送nread
                memset(data, 0, 0x8000000);

                Vx7_0_RioReadDataL(chan, dstId, offset, data, len);
                printf("read data:\n");
                for(i = 0; i < len; i++){
                    printf("%02x ", data[i]);
                }
                printf("\n");
                break;
            case 2:
                // 发送门铃
                RioSendDoorbellL(chan, dstId, 0x1234);
                break;
            case 3:
                // 监控节点测试
                while(1){
                }
                break;
            default:
                break;
            }
        }else{
            printf("link down\n");
        }
    }

    if(mode == 'j'){
        /* 解调板测试 */

        // 5. 判断CPU模块和解调模块(通道0～3)是否建链, 如果建链再继续初始化，否则结束初始化
        MAINT_RD_REG(chan, 0x22, val);
        printf("channel:%d reg0x22:%04x ", chan, val);

        link = ((val >> 8) & 0x3);

        if(link == 3){
            printf("link up\n");

            // 5.1 为每个CPU板内部的srio模块分配rioId
            initChannel(chan, chan);

            // 5.2 为每个CPU板内部的srio模块分配逻辑ID，并建立lgcId和rioId之间的映射关系
            lgcId = 0xc0|chan;
            initRioIdL(chan, chan, lgcId, 0x0);

            // 5.3 映射每个解调板内部的k7和v7的rioId和lgcId
            for(int idx = 0; idx < 5; idx++){
                rioId = (chan << 4 | idx);
                lgcId = 0x9 + idx;
                initRioIdL(chan, rioId, lgcId, 0x0);

                // mw(chan, 0xff, 1, 0x60, rioId);    //需要确认是否由CPU侧配置对端设备的id??????
            }
            /******************* 解调模块初始化流程结束 *******************/
            switch(flag){
            case 0:
//                offset = 0x110000;
                Vx7_0_RioWriteDataL(chan, dstId, offset, &ldata, len);
                break;
            case 1:
                // 发送nread
                memset(data, 0, 0x8000000);

//                offset = 0x118000;
                Vx7_0_RioReadDataL(chan, dstId, offset, data, len);
                printf("read data:\n");
                for(i = 0; i < len; i++){
                    printf("%02x ", data[i]);
                }
                printf("\n");
                break;
            case 2:
                // 发送门铃
                RioSendDoorbellL(chan, dstId, 0x1234);
                break;
            default:
                break;
            }
        }else{
            printf("link down\n");
        }
    }

    /* 每次z7烧录或更新Bit程序后，都需要执行以下复位操作 */
    if(mode == 'p'){
        /* cpu板的fpga核和1800端口及对端设备复位 */
        p2sRioOutputRst(chan);
        usleep(100 * 1000);

        rioSwiPortReset(chan, 0xff, 1, 0);
        rioSwiPortReset(chan, 0xff, 1, 12);
        rioSwiPortReset(chan, 0xff, 1, 16);
        usleep(100 * 1000);

        /* 复位后需要重新初始化FPGA核 */
        p2s_pcieRequstIdSet(0x300);
        rioInboundInit();
        usleep(100 * 1000);

        initChannel(chan, chan);
    }

    // 读取v7发送过来的数据
    if(mode == 'r'){
        memset(data, 0, 0x8000000);
//        catchInbData(offset, data, len);

        printf("inb data:\n");
        for(i = 0; i < len; i++){
            printf("%02x ", data[i]);
        }
        printf("\n");
    }

    // 门铃接收任务
    if(mode == 'd'){
        pthread_create(&tid, NULL, dbTask, NULL);
        if(tid == 0){
            printf("pthread_create err\n");
            return ;
        }

        while(1){
        }
    }

    if(mode == 't'){
        getK7Temp(&temp);
        printf("K7 TEMPRATURE:%.2lf\n", temp);
    }
}
