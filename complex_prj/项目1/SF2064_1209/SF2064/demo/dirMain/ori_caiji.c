#include "ProgmaPro.h"
#include "p2sFunc.h"
#include "swiApi.h"

/****************************************** 测试函数 *******************************************/
void main(int argc, char **argv)
{
    int i = 0;
    char *data;
    
    int initFlag    = atoi(argv[1]);
    int channel     = atoi(argv[2]);
    int rioScanFlag = atoi(argv[3]);

    pthread_t tid;

    initP2s();
    //printf("physaddr %x\n", initP2s());

    data = malloc(30 * 0x100000);
    memset(data, 0, 30 * 0x100000);

    for(i = 0; i < 30 *0x100000; i++){
	    data[i] = i % 256;
    }

    /* 加载p2s驱动后第一次运行测试函数, 需要配置*/
    if(initFlag == 0){
        p2s_pcieRequstIdSet(0x300);

        /* 配置k7近端回环 */
        MAINT_WR_REG(channel, 0x34, 0);

        /* 配置inbound */
        rioInboundInit();
    }

    initChannel();
    if(rioScanFlag == 0){
        /* 手动设置直连通道端口的rioid, logicid, phyid */
        //initRioIdL(channel, 0xff, 0x23, 0x0);
        initRioIdL(channel, 0x1, 0x23, 0x0);
    }else{
        srioInit(channel);

	if(pthread_create(&tid, NULL, monitorSwiPortTsk, &channel) != 0){
		printf("[ERR: %s %d]@@@@@@@@@@@@@@@@@@@pthread create failed\n", __FUNCTION__, __LINE__);
		return ERROR;
	}

	//pthread_join(tid, NULL);
    }

    /* 为每个通道设置id, 默认id为0~7 */
    //initChannel();

    int val = 0, cnt = 1;

    do{
        printf(" 0x24:    ");
       for(i = 0; i < 8; i++){
            MAINT_RD_REG(i, RIO_DEVICE_ID, val);
            printf("%x ", val);
       }

        val = 0;
        printf(" 0x60:    ");
       for(i = 0; i < 8; i++){
            mr(i, 0xff, 0, 0x60, &val);
            printf("%x ", val);
       }

        printf("\n");
        usleep(10*1000);
    }while(cnt--);

#if 1
    for(i = 0; i < 8; i++){
	    MAINT_RD_REG(i, 0x22, val);
	    printf("channel:%d link_status:%x\n", i, val);

//            MAINT_RD_REG(i, 0x34, val);
//            printf("channel:%d loopback:%x\n", i, val);

    }
#endif

#if 0
    Vx7_0_RioWriteDataL(channel, 0x23, 0, data, 256);
    printf("nwrite\n"); 
    //RioSendDoorbellL(channel, 0x23, 0xff5a);
#endif    

#if 0
    /* 在内核空间打印inb数据 */
    printInbData(256);
#endif
    
#if 0 
    /* 在用户空间打印inb数据 */
    int fd = open("/dev/pcie2srio_driver", O_RDWR | O_NDELAY);
    unsigned int inbAddr = getInbAddr();
    unsigned char *fpga_addr;
    //printf("inbAddr:%llx\r\n",inbAddr);
    if(inbAddr){
        fpga_addr = (unsigned char *)mmap(NULL, 0x1000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, inbAddr);
    }
    
    if(fpga_addr == MAP_FAILED){
        printf("[ERR] mmaping memory failed\n");
        return -1;
    }

    for(i = 0; i < 32; i++){
	    printf("%x ", fpga_addr[i]);
    }

    printf("\n");
#endif

#if 1
    //for(i=0;i<0x400;i++)
    //  fpga_addr[i] = (i+133) & 0xff;
    memset(data, 0xff, 30 * 0x100000);

    //for(i = 0; i < 1; i++){
    Vx7_0_RioReadDataL(channel, 0x23, 0, data, 0x100);
    //}

    if(!data){
        printf("nread: data is empty\n");
    }
    
    printf("now data: ");
    for(i = 0; i < 256/8; i++){
	    printf("%08x ", *((unsigned long*)data + i));
    }
    printf("\n");
#endif
    free(data);

//    while(1){
//    }
}
