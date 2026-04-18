#include "p2sFunc.h"
#include "p2sDevInfo.h"
#include "nms1800.h"
#include "sysSrio.h"
#include "swiApi.h"

#include <errno.h>
#include <sys/un.h>
#include <sys/ioctl.h>

/****************************************** nms1800 *******************************************/
struct nms1800_port_map nms1800_quadrant_map[QUADRANT_NUM][QUADRENT_SEL_NUM][QUADRENT_MAX_PORT_NUM] = {
    {                               /* Quadrant0 */
        {                           /* QUADx_CONFIG : 2'b00 */
            {0,  4, 0,  0},
            {4,  4, 4,  16},
            {8,  4, 8,  32},
            {-1, -1, -1, -1},
            {-1, -1, -1, -1}
        },
        {                           /* QUADx_CONFIG : 2'b01 */
            {0,  2,  0,  0},
            {0,  2, 12,  2},
            {4,  4, 4,  16},
            {8,  4, 8,  32},
            {-1, -1, -1, -1}
        },
        {                           /* QUADx_CONFIG : 2'b10 */
            {0,  2,  0,  0},
            {0,  2, 12,  2},
            {4,  4,  4,  16},
            {8,  2,  8,  32},
            {8,  2, 16,  34}
        },
        {                           /* QUADx_CONFIG : 2'b11 */
            {0,  2,  0,  0},
            {0,  1, 12,  2},
            {0,  1, 16,  3},
            {4,  4, 4,  16},
            {8,  4, 8,  32}
        }
    },
    {                               /* Quadrant1 */
        {                           /* QUADx_CONFIG : 2'b00 */
            {1 , 4  , 1 , 4},
            {5 , 4  , 5 , 20},
            {9 , 4  , 9 , 36},
            {-1, -1, -1, -1},
            {-1, -1, -1, -1}
        },
        {                           /* QUADx_CONFIG : 2'b01 */
            {1 , 2  , 1 , 4},
            {1 , 2  , 13 , 6},
            {5 , 4  , 5 , 20},
            {9 , 4  , 9 , 36},
            {-1, -1, -1, -1}
        },
        {                       /* QUADx_CONFIG : 2'b10 */
            {1 , 2  , 1 , 4},
            {1 , 2  , 13 , 6},
            {5 , 4  , 5 , 20},
            {9 , 2  , 9 , 36},
            {9 , 2  , 17 , 38}
        },
        {                       /* QUADx_CONFIG : 2'b11 */
            {1 , 2  , 1 ,  4},
            {1 , 1  , 13 , 6},
            {1 , 1  , 17 , 7},
            {5 , 4  , 5 , 20},
            {9 , 4  , 9 , 36}
            
        },
    },
    {                               /* Quadrant2 */
        {                           /* QUADx_CONFIG : 2'b00 */
            {2  , 4,  2 , 8},
            {6  , 4,  6 , 24},
            {10 , 4, 10 , 40},
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1}
        },
        {                           /* QUADx_CONFIG : 2'b01 */
            {2  , 2,  2 , 8},
            {2  , 2,  14, 10},
            {6  , 4,  6 , 24},
            {10 , 4, 10 , 40},
            {-1, -1, -1 , -1}
        },
        {                           /* QUADx_CONFIG : 2'b10 */
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1}
        },
        {                           /* QUADx_CONFIG : 2'b11 */
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1}
        },
        
    },
    {                               /* Quadrant3 */
        {                           /* QUADx_CONFIG : 2'b00 */
            {3,  4,  3,  12},
            {7,  4,  7,  28},
            {11,  4, 11, 44},
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1}
        },
        {                           /* QUADx_CONFIG : 2'b01 */
            {3,  2,  3,  12},
            {3,  2,  15,  14},
            {7,  4,  7,  28},
            {11, 4, 11,  44},
            {-1, -1, -1 , -1}
        },
        {                           /* QUADx_CONFIG : 2'b10 */
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1}
        },
        {                           /* QUADx_CONFIG : 2'b11 */
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1},
            {-1, -1, -1 , -1}
        }
    }
};

extern struct rioidMap_s rioidMap[8];
int swiPort[PORTS_CNT] = {0, 12, 16};    //{2, 4, 5, 6};    // 29s 模块内部1800使用的�??口号
PORT_INFO_T port[PORTS_CNT];

/****************************************** �?地�??口状态查�? *******************************************/

/*
*先输出协�?复位对�??,然后再�?�位�?己rioip--能有效清除�??口的错�??状�?
*  ---注意,如果对方是nms1800�?能会复位整个交换�?
*/
int p2sRioOutputRst(int channel)
{
	MAINT_WR_REG(channel, RIO_LINK_RST, 1);
	MAINT_WR_REG(channel, RIO_LINK_RST, 0);
	
    usleep(1000 * 500);

	return OK;
}

/*
*设置�?地节�?
*如果�?地节点使用的�?721�?�?,需要�?�置0x13c�?0x15c寄存�?;
*如果是DSP6678还需要使能全接收.
*/
int rioHostDevSet(int channel)
{
	int did;
	if (mr(channel, 0xFF, 0, 0x0, &did) != 1) {
		printf("get rioReg failed.");
		return 0;
	}

	return 1;
}

/*
*首先保证与CPU相连接的FPGA�?口工作�?�常
*	返回�?: -1 -�?地�??�?link失败
*			0 -与FPGA连接的不�?交换�?,不需要后面的�?链操�?
*			1 -与FPGA连接的是交换�?
*			2 -�?口�?�常
*			3 -FPGA�?地�??口异�?,需要恢复�?��??�?(此时�?�?link-up)
*/
int getLocalPortStatus(int channel)
{
	int ret;
	unsigned int regv;

	ret = mr(channel, 0xFF, 0, RIO_SWITCH_ERR_STAT_CSR(0), &regv);
	if (ret != OK) { 
		printf("maint read failed. \n");
		return ERROR;
	}
	if (regv & 0x1) {
		printf("localport No-link, status = 0x%08x\n", regv);
		return ERROR;
	}
	if (regv & 0x00010104) {
		printf("localport is error stopped, status = 0x%08x\n", regv);
		return 3; 
	}
	if (regv & 0x02) {
		printf("srio localport is OK 0x%08x\n", regv);
	}
	else {
		printf("localport link status is not OK, status = 0x%08x\n", regv);
		return ERROR;
	}

	mw(channel, 0xFF, 0, RIO_SWITCH_ERR_STAT_CSR(0), regv);
	return OK;
}



/*********************************************************************
*函数功能: 交换机�??口�?�位
*			这个函数会�?�位�?�?和�?��??�?�?,清除�?口的错�??状�?
*函数参数: hop,到达�?级跳�?
*			swiId,一�?hop�?�?能有很�?�个交换�?
*			port,要�?�位的交换机�?�?
*/
int rioSwiPortReset(unsigned short channel, unsigned short swiId, unsigned char hop, unsigned int port)
{
	struct nms1800_port_map *pinfo;
	unsigned int lane;
	unsigned int regv;
		
	pinfo = lane2PortMapping(channel, swiId, hop, port);
	if (pinfo == NULL) {
		printf("swi:0x%x-p%d hop%d 获取port到lane的映射关系失�?.\n", swiId, port, hop);
		return ERROR;
	}
	printf("swi:0x%x-p%d h%d pll:%d width:%d port:%d lane:%d\n",
		swiId, port, hop, pinfo->pll, pinfo->width,	pinfo->port, pinfo->lane);
		
	/* 关闭所有事�? */
	ASSERT_ERROR(mw(channel, swiId, hop, RIO_SWITCH_ERROR_RATE_ENABLE(port), 0x0));
	ASSERT_ERROR(mw(channel, swiId, hop, RIO_SWITCH_ERROR_RATE_THRESHOLD(port), 0x0));
	/* 关闭lane的错�?事件报告 */
	for (lane = 0; lane < pinfo->width; lane++) 
		ASSERT_ERROR(mw(channel, swiId, hop, RIO_SWITCH_LANE_ERROR_RATE_ENABLE(lane), 0x0));
		
	/* 将PORT_LOCKOUT/STOP_ON_PORT_FAIL_ENC_EN/DROP_ENABLE清零 */
	ASSERT_ERROR(mr(channel, swiId, hop, RIO_SWITCH_PORT_CTL1(port), &regv));
	// regv &= ~(0xE);
	regv &= ~(0xa);
	ASSERT_ERROR(mw(channel, swiId, hop, RIO_SWITCH_PORT_CTL1(port), regv));
	/* 丢弃掉未�?认的�?,清除ackIDs */
	ASSERT_ERROR(mw(channel, swiId, hop, RIO_SWITCH_PORT_ACKID(port), 0x80000000));
	/* 复位对�??设�?? */
	ASSERT_ERROR(mw(channel, swiId, hop, RIO_SWITCH_LINK_MAINT_REQUEST(port), 0x3));

	usleep(5 * 1000);

	/* 复位�?地�??�? */
	ASSERT_ERROR(mw(channel, swiId, hop, RIO_SWITCH_DEVICE_RESET_CTL, (0x80000000 | (1<<port))));
	/* 刚才已经发送了复位控制�?,并且已经清除了本地�??口的ackid
	*所以这里发送依�?link-request请求就�?�了
	*/
	ASSERT_ERROR(mw(channel, swiId, hop, RIO_SWITCH_LINK_MAINT_REQUEST(port), 0x4));
	
	/* 必�?�的延时,让phy有时间从错�??�?恢�?�出�? */
	sleep(1);
	return OK;
}

/*
*�?函数功能�?�?保本地�??口�?�常.
*	1.调用此函数前请确认交换机的�?�位操作�?�?口�?�位(前面I2C设置);
*	2.要保证本�?口和对方�?口之间的ACKID同�??,�?前是使用复位的方�?;
*	3.再�?�查本地�??口是�?link正常
*/
int rioCheckLocalPort(int channel)
{
	/* 发送协�?复位,并�?�位�?己的rioip */
//         p2sRioOutputRst(channel);

	/* 设置�?地节�? */
	rioHostDevSet(channel);
	
	/* 等待�?地�??口连接�?�常 */
	int times, ret;
	for (times = 0; times < 6; times++) {	
		ret = getLocalPortStatus(channel);
		
		if(ret == OK) {
			return OK;
		}	
		usleep(1000 * 200);

		if (ret == 3){
			// rioSwiPortReset(channel, 0xff, 1, 4);
			// p2sRioOutputRst(channel);
		} 
	}

	return ERROR;
}

/****************************************** �?由配�? *******************************************/
/* 设置全局�?由表,直接设置模式 */
int rioSwiSetRoute_D(unsigned short channel, unsigned short swId, unsigned short hop, unsigned short rioid, unsigned short routePort)
{
    return mw(channel, swId, hop, RIO_SWITCH_BCAST_DEVICE_ROUTE(rioid), routePort);
}

int rioSwiGetRoute_D(unsigned short channel, unsigned short swId, unsigned short hop, unsigned short rioid, unsigned int *rPort)
{
    return mr(channel, swId, hop, RIO_SWITCH_BCAST_DEVICE_ROUTE(rioid), rPort);
}

/* 设置�?口路由表,直接设置模式 */
int rioSwiSetPortRoute_D(unsigned short channel, unsigned short swId, unsigned short hop, int loaclId, int srcPort, int targetId, int targetPort)
{
	unsigned int regforward = RIO_SWITCH_PORT_DEVICE_ROUTE(srcPort, targetId);
	unsigned int regReverse = RIO_SWITCH_PORT_DEVICE_ROUTE(targetPort, loaclId);
	mw(channel, swId, hop, regforward, targetPort);
	mw(channel, swId, hop, regReverse, srcPort);
    return 0;
}

/****************************************** swi�?口状态�?�理 *******************************************/

/*
*清除�?�?lockout状态并将输入输出使能打开
*/
int rioSwiPortEnable(unsigned short channel, unsigned short rioid, unsigned short hop, int port)
{
	unsigned int regv;
	//printf("channel:%d\n", channel);
	ASSERT_ERROR(mr(channel, rioid, hop, RIO_SWITCH_PORT_CTL1(port), &regv));
	
	if ((regv&RIO_PORT_N_CTL_EN_RX_SER) && (regv&RIO_PORT_N_CTL_EN_TX_SER))
		return OK;
	regv &= ~RIO_PORT_N_CTL_LOCKOUT; 	/* 清除lockout */
	regv |= (RIO_PORT_N_CTL_EN_RX_SER | RIO_PORT_N_CTL_EN_TX_SER); /* 设置TX/RX enable */
	ASSERT_ERROR(mw(channel, rioid, hop, RIO_SWITCH_PORT_CTL1(port), regv));

#if 1
	mr(channel, rioid, hop, RIO_SWITCH_PORT_CTL1(port), &regv);
	// printf("[DBG] port:%d reg:0x158 val:%x\n", port, regv);
#endif

	return OK;
}

/*
*获取交换机�??口状�?
*	交换机有3种状�?:没有link, �?口�?�常, link-ok但�??口有错�??
*返回�?:
*		1 -link-down
*		2 -link-ok
*		3 -link-err,但�??口异常需要做�?口恢�?
*		-1 -这个节点维护包�?�问失败
*/
int rioSwiPortStatus(unsigned short channel, unsigned int rioId, unsigned int hop, unsigned int port, int pri, int *r158)
{
	volatile unsigned int reg158 = 0;

	sem_wait(&port_stat_sem);

	ASSERT_ERR_REL(mr(channel, rioId, hop, RIO_SWITCH_ERR_STAT_CSR(port), &reg158), port_stat_sem);
	ASSERT_NUL_REL(reg158, port_stat_sem);
		
	/*情况1,没有link,有时候会�?0x0301这�?�情�?,�?能是掉链�?.
		但是不�?�怎样在当前只要没有link就退�? */ 
	if ((reg158&SW_PORT_LINK_DOWN) == SW_PORT_LINK_DOWN) { 
		sem_post(&port_stat_sem);
		if (r158) *r158 = reg158;
		return SW_PORT_LINK_DOWN;
	}

	/*情况2,�?口异�?-送去做�??口错�?恢�?? */
	if ( ((reg158&SW_PORT_LINK_ERR)==0)
		||((reg158&SW_PORT_LINK_ERR)==SW_PORT_LINK_ERR)
		||(reg158&0x00050504) ) {
		if (pri) {
                        printf("交换节点:0x%x 端口:%d 状态异常. 0x%08x\n", rioId, port, reg158);
		}
		sem_post(&port_stat_sem);
		if (r158) *r158 = reg158;
		return SW_PORT_LINK_ERR;
	}
	
	/*情况3,�?口�?�常-如果有可�?w1c的需要清除掉 */
	ASSERT_ERR_REL(mw(channel, rioId, hop, RIO_SWITCH_ERR_STAT_CSR(port), reg158), port_stat_sem);
	sem_post(&port_stat_sem);
	if (r158) *r158 = reg158;
	return SW_PORT_LINK_OK;
}

/*
*清除交换机�??口错�?状�?
*/
int clearPortErrState(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned int port)
{	
	int ret;
	int cnt;
	unsigned int reg158;

	for (cnt = 0; cnt < 3; cnt++) {
		ret = rioSwiPortStatus(channel, swiId, hop, port, 0, &reg158);
		if (ret == SW_PORT_LINK_OK) { /* �?口�?�常,返回OK */
			return OK;
		}
		else if (ret == SW_PORT_LINK_ERR) { /* �?口错�?,�?复一�? */
			rioSwiPortReset(channel, swiId, hop, port);
			printf("swi:0x%x-p%d reg158:0x%x. reset %d times.", 
				swiId, port, reg158, cnt+1);
		} 
		else {
			return ERROR;
		}
	}
	return ERROR;
}

/*
*函数功能: 探测这个�?口是�?link
*函数参数: pNode,交换机节点句�?
*		  port,�?口号
*/
static int rioPortIsActive(unsigned short channel, PORT_INFO_T *pInf)
{
	int reg158;
	int speed;
	unsigned short port = pInf->portNo;

	/* 将�??口默认状态�?�置为link-down */
	ASSERT_ERROR(pInf->hwStatus = rioSwiPortStatus(channel, 0xff, 1, port, 1, &reg158));
//	dbg("swi:0x%x-p%d reg158:0x%08x", pNode->id.rioId, port, reg158);

	switch (pInf->hwStatus) {
	case SW_PORT_LINK_DOWN: /* link-down,继续尝试不同的波特率 */
		// speed = portSpeedAutoNego(pNode, port);
		// if (speed == ERROR)
		// 	return FALSE;
		pInf->logicStatus = SW_PORT_LINK_DOWN;
		return ERROR;
		break;
		
	case SW_PORT_LINK_OK: /* �?�?OK */
		pInf->logicStatus = SW_PORT_LINK_OK;
		pInf->online      = 1;
		break;

	case SW_PORT_LINK_ERR:  /* 需要进行错�?恢�?? */
		if (clearPortErrState(channel, 0xff, 1, port) == ERROR) {
			pInf->logicStatus = SW_PORT_LINK_ERR;
			pInf->online      = 1;
			return ERROR;
		}
		break;
	
	default:
		return ERROR;
	}

	/* �?口�?�常,则把输入输出使能打开 */
	ASSERT_ERROR(rioSwiPortEnable(channel, 0xff, 1, port));
	/* 把速率和�?�度记录下来 */
	ASSERT_ERROR(pInf->speed = rioSwiGetPortSpeed(channel, 0xff, 1, port)); 
	ASSERT_ERROR(pInf->width = rioSwiGetPortWidth(channel, 0xff, 1, port)); 
	// pInf->portStat = SW_PORT_LINK_OK;
	printf("switch:0x%x-port%d linkUp. speed:%d width:%dx. reg158:0x%x\n", 
	 	pInf->rioId, port, pInf->speed, pInf->width, reg158);
	return OK;
}

/*
*设置节点设�?�srioid reg0x60
*	dstPortID, 旧的srio-id,这个id必须存在,因为要修改远�?设�?�的id,首先要保证路由到�?
*	hopcount,
*	newdeviceid, 新srio-id
*/
int rioSetBaseDevId(unsigned int channel, unsigned int dstPortID, unsigned char hopcount, unsigned short newdeviceid)
{
    return mw(channel, dstPortID, hopcount, RIO_BASE_ID_CSR, ((newdeviceid<<16)|newdeviceid));
}

int rioGetBaseDevId(unsigned int channel, unsigned int dstPortID, unsigned char hopcount, unsigned short newdeviceid)
{
	int nowId;

    mr(channel, dstPortID, hopcount, RIO_BASE_ID_CSR, &nowId);

	if((nowId&0xffff) == newdeviceid){
		printf("OK: nowid:%x setid:%x\n", nowId&0xffff, newdeviceid);
		return OK;
	}

	// printf("nowid:%x setid:%x\n", nowId&0xffff, newdeviceid);
	return ERROR;
}

/*
*设置对�??设�?�Host Base deviceID Lock CSR寄存器�?,reg68
*/
static int rioSetDevBaseIdLockReg(unsigned short channel, unsigned int dst, unsigned int hop, unsigned short id)
{
	return mw(channel, dst, hop, RIO_HOST_BASE_DEVID_LOCK, id);
}

/*
*获取对�??设�?�Host Base deviceID Lock CSR寄存器�?,reg68
*/
static int rioGetDevBaseIdLockReg(unsigned short channel, unsigned int dst, unsigned int hop, unsigned int *id)
{
	return mr(channel, dst, hop, RIO_HOST_BASE_DEVID_LOCK, id);
}

/*
*锁定rioid
*/
int rioSetRioIdLockReg(unsigned short channel, unsigned short rioid, unsigned short hop)
{
	unsigned int regv;
	rioGetDevBaseIdLockReg(channel, rioid, hop, &regv);
	if (regv == 0xFFFF) {
		ASSERT_ERROR(rioSetDevBaseIdLockReg(channel, rioid, hop, rioid));
	}
	else if (regv != rioid) {
		ASSERT_ERROR(rioSetDevBaseIdLockReg(channel, rioid, hop, regv));
		ASSERT_ERROR(rioSetDevBaseIdLockReg(channel, rioid, hop, rioid));
	}
	else {
		;
	}
	return OK;
}

/*
*更改�?点�?��?�DISCV标志,reg0x13c
*/
static int rioSetDiscv(unsigned short channel, unsigned int rioId, unsigned int hop)
{
	unsigned int regv;
	mr(channel, rioId, hop, RIO_PORT_GEN_CTRL_CSR, &regv);
	regv |= 0x20000000;
	return mw(channel, rioId, hop, RIO_PORT_GEN_CTRL_CSR, regv);
}

/*
*获取节点设�?�逻辑ID
*/
unsigned int rioGetDevLgcId(unsigned short channel, unsigned int rioId, unsigned int hop, unsigned short *logicId)
{
	reg6cUnion ctcsr = {0};
	mr(channel, rioId, hop, RIO_COMPONENT_TAG_CSR, &ctcsr.ctcsr);
	*logicId = ctcsr.bit.logicId&0xFFFF;
	return ctcsr.ctcsr;
}

/*
*获取节点设�?�物理ID
*/
unsigned int rioGetDevPhyId(unsigned short channel, unsigned int rioId, unsigned int hop, unsigned int *phyId)
{
	reg6cUnion ctcsr = {0};
	mr(channel, rioId, hop, RIO_COMPONENT_TAG_CSR, &ctcsr.ctcsr);
	*phyId = ctcsr.ctcsr;
	return(*phyId);
}

void rioShowLinkStatus(unsigned short channel)
{
	int i, val;

	for(i = 0; i < 18; i++){
		val = 0;
		mr(channel, 0xff, 1, RIO_SWITCH_PORT_ACKID(i), &val);
		printf("port:%2d %8c reg148:%08x", i, ' ', val);

		val = 0;
		mr(channel, 0xff, 1, RIO_SWITCH_ERR_STAT_CSR(i), &val);
		printf("%8c reg158:%08x", ' ', val);

		val = 0;
		mr(channel, 0xff, 1, RIO_SWITCH_PORT_CTL1(i), &val);
		printf("%8c reg15c:%08x\n", ' ', val);
    }
}

// pthread_mutex_t port_mutex = PTHREAD_MUTEX_INITIALIZER;

/* RIO�?链函�?
 * channel: pcie转srio的通道�?, k7�?有两�?连接交换�?�?
 */
int rioScan(int channel)
{
	int i = 0;
	unsigned int rioid, lgcid, phyid;

	if(sem_init(&port_stat_sem, 0, 1) < 0){
		printf("Maint_sem_init err\n\n");
		return ERROR;
	}

        printf("channel:%d\n", channel);

	rioSwiPortEnable(channel, 0xff, 1, 4);
	rioSwiSetRoute_D(channel, 0xff, 1, channel, 4);

	printf("-------------- start scan --------------\n");
	for(; i < PORTS_CNT; i++){
		printf("-------------- port:%d\n", swiPort[i]);

		port[i].portNo      = swiPort[i];
		port[i].logicStatus = SW_PORT_LINK_DEF;
		port[i].hwStatus    = SW_PORT_LINK_DEF;
                port[i].online	    = 0;
		port[i].rioId       = 0xff;
		port[i].speed       = 0;
		port[i].width       = 0;
		port[i].hop         = 2;	

                printf("enable port:%d\n", port[i].portNo);
		rioSwiPortEnable(channel, 0xff, 1, port[i].portNo);
		if (rioPortIsActive(channel, &port[i])) {

			rioid = ((channel << 4) + (i & 0xf));
			port[i].rioId = rioid;

			if (port[i].hwStatus == SW_PORT_LINK_OK){
				printf("switch:0xff-port:%d rioId:%x setting route\n", port[i].portNo, port[i].rioId);

				int times = 0;
/*
#if 1
                                rioSetBaseDevId(channel, port[i].rioId, 2, port[i].rioId);
                                rioGetBaseDevId(channel, port[i].rioId, 2, port[i].rioId);

#else
                                rioSetBaseDevId(channel, 0xff, 2, port[i].rioId);
                                rioGetBaseDevId(channel, 0xff, 2, port[i].rioId);
#endif
				/* 添加rioId到指定�??口的�?�? */
				rioSwiSetRoute_D(channel, 0xff, 1, port[i].rioId, port[i].portNo);

                                rioSetRioIdLockReg(channel, port[i].rioId, 2);
                                rioSetDiscv(channel, port[i].rioId, 2);

				int baseId = 0x200025;

				mw(channel, port[i].rioId, 2, 0x6c, baseId + (i << 2));
				usleep(100);
				int id = 0;
                                mr(channel, port[i].rioId, 2, 0x6c, &id);

				rioGetDevPhyId(channel, port[i].rioId, 2, &phyid);
				rioGetDevLgcId(channel, port[i].rioId, 2, &lgcid);

				lgcid &= 0xff;
#if 1
				rioidMap[channel].idR2L[rioid] = lgcid;
				rioidMap[channel].idL2R[lgcid] = rioid;
				rioidMap[channel].idR2P[rioid] = phyid;
#else
				initRioIdL(channel, rioid, lgcid, phyid);
#endif
				port[i].lgcid                  = lgcid;

				/* 添加logicId到指定�??口的�?�? */
				rioSwiSetRoute_D(channel, 0xff, 1, rioidMap[channel].idR2L[rioid], port[i].portNo);

				printf("switch:0xff-port:%d is linkup. rioId:%x phyid:%x lgcid:%x\n", port[i].portNo, port[i].rioId, phyid, rioidMap[channel].idR2L[rioid]);
			}					
		}else{
			printf("switch:0xff-port:%d is not linkup\n", port[i].portNo);
		}
	}

	printf("\n\n-------------- finish scan --------------\n\n");
}

/* 链路�?口维护任�? */
void *monitorSwiPortTsk(int *channel){
        int i, baseId = 0x200025, cnt;
        int reg158;
	unsigned int rioid, lgcid, phyid;

        printf("channel:%d monitor task\n", *channel);
	while(1){
		// pthread_mutex_lock(&port_mutex);

		for(i = 0; i < PORTS_CNT; i++){
			//1. get current port status
			port[i].hwStatus = rioSwiPortStatus(*channel, 0xff, 1, port[i].portNo, 0, NULL);
			
			//2. LINK_OK�?口状态发生变�?
			if(port[i].online && port[i].hwStatus != SW_PORT_LINK_OK){
				if(port[i].hwStatus == SW_PORT_LINK_ERR){
					/* �?口下�?*/
					port[i].online      = 0;
					port[i].logicStatus = SW_PORT_LINK_ERR;

					/* 删除�?�? */
					rioSwiSetRoute_D(*channel, 0xff, 1, port[i].rioId, 0xDF);
					printf("port:%d is link down\n", port[i].portNo);
				}
				if(port[i].hwStatus == SW_PORT_LINK_DOWN){
					/* �?口下�?*/
					port[i].online = 0;
					port[i].logicStatus = SW_PORT_LINK_DOWN;
					
					// C1驱动会自协商�?口速率rioSwiPortSpeedAutoNego, �?驱动暂未移�??

					/* 删除�?�?  */
					rioSwiSetRoute_D(*channel, 0xff, 1, port[i].rioId, 0xDF);
				}
			}

			//3. 监控下线�?�?
			if(port[i].online == 0){
				//4. �?口重新上线，恢�?�路�?
				if(port[i].hwStatus == SW_PORT_LINK_OK){
					port[i].online = 1;
					port[i].logicStatus = SW_PORT_LINK_OK;
					
					/* 如果�?口�??一次上线需要分配id和获取lgcid */
					if(port[i].rioId == 0xff){
						rioid = ((*channel << 4) | (i & 0xf));
						port[i].rioId = rioid;

                                                mw(channel, port[i].rioId, 2, 0x6c, baseId + (i << 2));
                                                usleep(100);
						rioGetDevPhyId(channel, port[i].rioId, 2, &phyid);
						rioGetDevLgcId(channel, port[i].rioId, 2, &lgcid);
					
						port[i].lgcid = lgcid;
						
						initRioIdL(channel, rioid, lgcid, phyid);
					}
					
					rioSwiSetRoute_D(*channel, 0xff, 1, port[i].rioId, port[i].portNo);
					
					printf("swi:0xff-port:%d is link up. rioId:%x lgcid:%x\n", port[i].portNo, port[i].rioId, port[i].lgcid);
				}
				//5. 异常�?口进行异常恢�?
				if(port[i].hwStatus == SW_PORT_LINK_ERR){
					if(clearPortErrState(*channel, 0xff, 1, port[i].portNo) == OK){
						port[i].online = 1;
						port[i].logicStatus = SW_PORT_LINK_OK;
					}
				}
			}
		}
		// pthread_mutex_lock(&port_mutex);
		usleep(1000 * 500);
	}
}

#if 0
int runSrioLinkTsk(int channel)
{
	pthread_t tid;

	if(pthread_create(&tid, NULL, monitorSwiPortTsk, &channel) != 0){
		printf("[ERR: %s %d]@@@@@@@@@@@@@@@@@@@pthread create failed\n", __FUNCTION__, __LINE__);
		return ERROR;
	}

	pthread_join(tid, NULL);

	return OK;
}
#endif

/****************************************** nms1800 *******************************************/
struct nms1800_port_map* lane2PortMapping(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned int port)
{
    struct nms1800_port_map* map;
    int quadrant_id = port % 4;
    int quadrant_plane;
    unsigned int quadrant = 0;
    int i;

	/* 有时候�?�取quad会失�?,这里多�?�一�? */
	mr(channel, swiId, hop, 0xf20200, &quadrant);
	if (mr(channel, swiId, hop, 0xf20200, &quadrant) != OK) {
		printf("swi:0x%x-p%d get quad faile. 0x%x\n", swiId, port, quadrant);
		quadrant = 0; /* 如果失败了就默�??quad�?0 */
	}
	
    quadrant_plane = (quadrant >> (2 * quadrant_id)) & 3;
    map = nms1800_quadrant_map[quadrant_id][quadrant_plane];
//	dbg("quadrant_id:%d quadrant_plane:%d", quadrant_id, quadrant_plane);
	
    for (i = 0; i < 5; i++) {
        if (map[i].pll < 0)
            continue;
        if ((signed char)port == map[i].port) {
            return &map[i];
        }
    }
    return NULL;
}

/*
*对nms1800配置ibert测试
*	�?以配�?单lane
*	speed: 1-1.25G,2-2.5G,3-3.125G,5-5G,6-6.25G
*/
void rioSwiIbert(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned char speed, unsigned int pll, unsigned int lane)
{
	int pll_div;
	int lane_ctl;
	unsigned int regv;
	
	if ((speed == 3) || (speed == 6))
		pll_div = 1;
	else 
		pll_div = 0;
	
	if ((speed == 5) || (speed == 6))
		lane_ctl = 0x028e001e;
	else
		lane_ctl = 0x028e000a;

	mw(channel, swiId, hop, (0xFF0000+0x10*pll), pll_div);
	mw(channel, swiId, hop, (0xFF8000+0x100*lane), lane_ctl);
	mw(channel, swiId, hop, 0xF20300, 0xbfffffff);
	
	sleep(1);

	mw(channel, swiId, hop, 0xF20300, 0x8003ffff);
	return;
}

/*
*获取交换机某�?口速度
*	return >=0:�?口的当前速度 ERROR:无�?��??�?
*/
SRIO_SPEED_T rioSwiGetPortSpeed(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned int port)
{
    struct nms1800_port_map *pinfo;
    unsigned int pll, lane, val;
    int i;

    pinfo = lane2PortMapping(channel, swiId, hop, port);
    if (pinfo == NULL) {
        printf("閼惧嘲褰噋ort閸掔�?ane閻ㄥ�?妲х亸鍕�鍙х化璇层亼鐠愶拷.");
        return ERROR;
    }
    printf( "pll:%d width:%d port:%d lane:%d\n", pinfo->pll, pinfo->width,  pinfo->port, pinfo->lane);

    ASSERT_ERROR(mr(channel, swiId, hop, PLL_Control1_CSR(pinfo->pll), &pll));
    ASSERT_ERROR(mr(channel, swiId, hop, LANE_CTRL_CSR(pinfo->lane), &lane));
    printf( "pll:%d,lane:%x\n", pinfo->pll, lane);
    for (i = 1; i < pinfo->width; i++) {
        ASSERT_ERROR(mr(channel, swiId, hop, LANE_CTRL_CSR(pinfo->lane + i), &val));
        printf( "pll:%d,i:%d,val:%x\n", pinfo->pll, i,val);
        if(val != lane){
            return ERROR;
        }
    }
//	printf(2, "pll:0x%x lane:0x%x", pll, lane);
	
    if ((pll & PLL_CTRL1_DIV_MASK) == PLL_CTRL1_DIV_SEL_1_2_5G) {
        if ((lane & 0x1e) == 0) {
            return RIO_SPEED_1_25G;
        } else if ((lane & 0x1e) == 0xa) {
            return RIO_SPEED_2_5G;
        } else if (((lane&0x1e) == 0x14) || (lane&0x1e) == 0x1e) {
            return RIO_SPEED_5G;
        } else {
            return ERROR;
        }
    } else {
        if ((lane & 0x1e) == 0xa) {
            return RIO_SPEED_3_125G;
        } else if (((lane&0x1e) == 0x14) || (lane&0x1e) == 0x1e) {
            return RIO_SPEED_6_25G;
        } else {
            return ERROR;
        }
    }
}

/* 
*设置�?口速度
*	pSwiEp 	控制器ID
*	port	�?口号
*	speed 	速度 
*	return 	OK:成功 <0:失败  
*/
int rioSwiSetPortSpeed(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned int port, SRIO_SPEED_T speed)
{
    unsigned int val;
	int up = 0;
    int i, pllModMark = 0;
	struct nms1800_port_map *pinfo;
	SRIO_SPEED_T readSpeed;
	
	/* 获取�?口的pll/lane信息 */
	pinfo = lane2PortMapping(channel, swiId, hop, port);
	if (pinfo == NULL) {
		return ERROR;
	}
	readSpeed = rioSwiGetPortSpeed(channel, swiId, hop, port);
    if (speed == readSpeed) /* �?口已经工作在该速度下了,直接返回 */
        return OK;

	if (readSpeed < speed)
		up = 1;
  
    /* disable port first */
	mr(channel, swiId, hop,    RIO_SWITCH_PORT_CTL1(port), &val);
	mw(channel, swiId, hop, RIO_SWITCH_PORT_CTL1(port),
					val | RIO_PORT_N_CTL_PORT_DISABLE);

	/* Speed up case */
	if (up) {
		/* Modify Tx/Rx Rate first, then pll group. */
		for (i = 0; i < pinfo->width; i++) {
			mr(channel, swiId, hop, LANE_CTRL_CSR(pinfo->lane + i), &val);
			val &= ~0x1e;
			if (speed == RIO_SPEED_1_25G)
				val |= 0;
			else if (speed == RIO_SPEED_2_5G || speed == RIO_SPEED_3_125G)
				val |= 0xa;
			else
				val |= 0x14;

			mw(channel, swiId, hop, LANE_CTRL_CSR(pinfo->lane + i), val);
		}
		/* set pll */
		mr(channel, swiId, hop, PLL_Control1_CSR(pinfo->pll), &val);
		val = (val & (~PLL_CTRL1_PWR_DOWN)); /* clear power down bit */
		if (speed == RIO_SPEED_1_25G || speed == RIO_SPEED_2_5G || speed == RIO_SPEED_5G) {
			if ((val & PLL_CTRL1_DIV_MASK) != PLL_CTRL1_DIV_SEL_1_2_5G) {
				val &= ~PLL_CTRL1_DIV_MASK; 	 /* clear DIV SEL BIT */
				val |= PLL_CTRL1_DIV_SEL_1_2_5G; /* select pll for 1.25/2.5/5g */
				pllModMark = 1;
			} 
		} else {
			if ((val & PLL_CTRL1_DIV_MASK) != PLL_CTRL1_DIV_SEL_3_6G) {
				val &= ~PLL_CTRL1_DIV_MASK;    /* clear DIV SEL BIT */
				val |= PLL_CTRL1_DIV_SEL_3_6G; /* select pll for 3.125/6.25g */
				pllModMark = 1;
			}
		}

		mw(channel, swiId, hop, PLL_Control1_CSR(pinfo->pll), val);

	/* Speed down case */
	} else {
		/* modify pll group  first, then Tx/Rx Rate */
		mr(channel, swiId, hop, PLL_Control1_CSR(pinfo->pll), &val);
		val = (val & (~PLL_CTRL1_PWR_DOWN)); /* clear power down bit */
		if (speed == RIO_SPEED_1_25G || speed == RIO_SPEED_2_5G || speed == RIO_SPEED_5G) {
			if ((val & PLL_CTRL1_DIV_MASK) != PLL_CTRL1_DIV_SEL_1_2_5G) {
				val &= ~PLL_CTRL1_DIV_MASK; 	 /* clear DIV SEL BIT */
				val |= PLL_CTRL1_DIV_SEL_1_2_5G; /* select pll for 1.25/2.5/5g */
				pllModMark = 1;
			} 
		} else {
			if ((val & PLL_CTRL1_DIV_MASK) != PLL_CTRL1_DIV_SEL_3_6G) {
				val &= ~PLL_CTRL1_DIV_MASK;    /* clear DIV SEL BIT */
				val |= PLL_CTRL1_DIV_SEL_3_6G; /* select pll for 3.125/6.25g */
				pllModMark = 1;
			}
		}
		mw(channel, swiId, hop, PLL_Control1_CSR(pinfo->pll), val);
		/* modify Tx/Rx Rate. */
		for (i = 0; i < pinfo->width; i++) {
			mr(channel, swiId, hop, LANE_CTRL_CSR(pinfo->lane + i), &val);
			val &= ~0x1e;
			if (speed == RIO_SPEED_1_25G)
				val |= 0;
			else if (speed == RIO_SPEED_2_5G || speed == RIO_SPEED_3_125G)
				val |= 0xa;
			else
				val |= 0x14;
			mw(channel, swiId, hop, LANE_CTRL_CSR(pinfo->lane + i), val);
		}
	}

    val = 0;
    val |= 1 << (18 + pinfo->pll);
    val |= 1 << port;
    val |= 0x80000000;
	mw(channel, swiId, hop, DEVICE_RESET_CONTROL, val);

	usleep(10 * 1000);

	mw(channel, swiId, hop, DEVICE_RESET_CONTROL, 0);

    /* enable port */
	mr(channel, swiId, hop,    RIO_SWITCH_PORT_CTL1(port), &val);
	mw(channel, swiId, hop,    RIO_SWITCH_PORT_CTL1(port), 
						(val & (~RIO_PORT_N_CTL_PORT_DISABLE)) | 0x00600000);
    return OK;
}

/*
*设置交换机�??口线速率并清除�??口错�?状�?
*/
int rioSwiChangeSpeedAndClean(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned int port, SRIO_SPEED_T speed)
{
	unsigned int reg158;
	int cnt;

	if (rioSwiSetPortSpeed(channel, swiId, hop, port, speed) == ERROR)
		return ERROR;

	usleep(100 * 1000);
	
	for (cnt = 0; cnt < 3; cnt++) {
		reg158 = 0;
		mr(channel, swiId, hop, RIO_SWITCH_ERR_STAT_CSR(port), &reg158);
	
		if ((reg158&0x1) == 0x1) {
			return ERROR;
		}
		else if (((reg158&0x3) == 0) /* 虽然报错,但是�?�?linkup,线速率�?正确�? */
			|| ((reg158&0x3) == 0x3)
			|| (reg158&0x00050504)) {
			rioSwiPortReset(channel, swiId, hop, port); 
		}
		else {
			mw(channel, swiId, hop, RIO_SWITCH_ERR_STAT_CSR(port), reg158);
			return OK;
		}
		sleep(1);
	}
	return OK;
}


/*
*打印SRIO交换机serdes参数
*/
int rioSwiSerdesShow(unsigned short channel, int rioid, int hop)
{
        unsigned int regv;
        unsigned int ix;
	/* step1: error and status REG */
	for (ix = 0; ix < 18; ix++) {
                mr(channel, rioid, hop, (0x158+0x20*ix), &regv);
		printf("port:%d 0x158:0x%x \n", ix, regv);
                usleep(2 * 1000);
	}
	/* step2: pll control REG */
	for (ix=0; ix<12; ix++) {
                mr(channel, rioid, hop, (0xFF1000+0x10*ix), &regv);
		printf("pll:%d 0xFF1000:0x%x \n", ix, regv);
                usleep(2 * 1000);
	}
	/* step3:  */
	for (ix = 0; ix < 12; ix++) {
                mr(channel, rioid, hop, (0xFF1008+0x10*ix), &regv);
		printf("pll:%d 0xFF1008:0x%x \n", ix, regv);
                usleep(2 * 1000);
	}
	/* step4: DFE 1 lane_REG */
	for (ix = 0; ix < 48; ix++) {
                mr(channel, rioid, hop, (0xFF8028+0x100*ix), &regv);
		printf("lane:%d 0xFF8028:0x%x \n", ix, regv);
                usleep(2 * 1000);
	}
	/* step5: DFE 2 lane_REG */
	for (ix = 0; ix < 48; ix++) {
                mr(channel, rioid, hop, (0xFF802C+0x100*ix), &regv);
		printf("lane:%d 0xFF802C:0x%x \n", ix, regv);
                usleep(2 * 1000);
	}
	/* step6:  */
	for (ix=0; ix<48; ix++) {
                mr(channel, rioid, hop, (0xFF8034+0x100*ix), &regv);
		printf("lane:%d 0xFF8034:0x%x \n", ix, regv);
                usleep(2 * 1000);
	}
	/* step7:  */
	for (ix = 0; ix < 48; ix++) {
                mr(channel, rioid, hop, (0xFF8030+0x100*ix), &regv);
		printf("lane:%d 0xFF8030:0x%x \n", ix, regv);
                usleep(2 * 1000);
	}
	return 0;
}

/*
*校验SRIO交换机serdes参数
*/
unsigned char rioSwiSerdesCheck(unsigned short channel, int rioid, int hop, int priFlag)
{
        unsigned int regv;
        unsigned int ix;
        unsigned char errNo = 0;

	for (ix = 0; ix < 12; ix++) {
                mr(channel, rioid, hop, (0xFF1000+0x10*ix), &regv);
		if (regv != 0x1E1557A8) {
			errNo |= 0x1;
			if (priFlag)
				printf("0x%x 0xFF1000 pll:%d err. 0x%x!=0x1E1557A8", rioid, ix, regv);
		}
	}

	for (ix = 0; ix < 12; ix++) {
                mr(channel, rioid, hop, (0xFF1008+0x10*ix), &regv);
		if (regv != 0x6A1B6400) {
			errNo |= 0x2;
			if (priFlag)
				printf("0x%x 0xFF1008 pll:%d err. 0x%x!=0x6A1B6400", rioid, ix, regv);
		}
	}

	for (ix = 0; ix < 48; ix++) {
                mr(channel, rioid, hop, (0xFF8028+0x100*ix), &regv);
		if (regv != 0x7800) {
			errNo |= 0x4;
			if (priFlag)
				printf("0x%x 0xFF8028 pll:%d err. 0x%x!=0x7800", rioid, ix, regv);
		}
	}

	for (ix = 0; ix < 48; ix++) {
                mr(channel, rioid, hop, (0xFF802C+0x100*ix), &regv);
		if (regv != 0x4071F) {
			errNo |= 0x8;
			if (priFlag)
				printf("0x%x 0xFF802C pll:%d err. 0x%x!=0x4071F", rioid, ix, regv);
		}
	}

	for (ix = 0; ix < 48; ix++) {
                mr(channel, rioid, hop, (0xFF8034+0x100*ix), &regv);
		if (regv != 0x9C422220) {
			errNo |= 0x10;
			if (priFlag)
				printf("0x%x 0xFF8034 pll:%d err. 0x%x!=0x9C422220", rioid, ix, regv);
		}
	}

	for (ix = 0; ix < 48; ix++) {
                mr(channel, rioid, hop, (0xFF8030+0x100*ix), &regv);
		if (regv != 0x45400090) {
			errNo |= 0x20;
			if (priFlag)
				printf("0x%x 0xFF8030 pll:%d err. 0x%x!=0x45400090", rioid, ix, regv);
		}
	}

	return errNo;
}

int rioSwiChangePortSpeed(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned int port, SRIO_SPEED_T speed)
{
	unsigned int value = 0;
	rioSwiSetPortSpeed(channel, swiId, hop, port, speed);
	usleep(200 * 1000);
	mr(channel, swiId, hop, RIO_SWITCH_ERR_STAT_CSR(port), &value);
	if ((value&0x3) == 0x2)
		return OK;
	else
		return ERROR;
}

/*
*获取�?口�?�度
*	返回�?: 4-4x 2-2x 1-1x
*/
int rioSwiGetPortWidth(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned int port)
{
	unsigned int regv;
	unsigned char pwidth;
	unsigned char initWidth;
	ASSERT_ERROR(mr(channel, swiId, hop, RIO_SWITCH_PORT_CTL1(port), &regv));
	if (regv == 0xdeadbeef) return ERROR;
	pwidth = (regv>>30)&0x3;
	initWidth = (regv>>27)&0x7;
	if (initWidth == 0x2)
		return 4;
	if (initWidth == 0x3)
		return 2;

	return 1;
}

/*
*设置�?口�?�度
*/
int rioSwiSetPortWidth(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned int port, unsigned char width)
{
	unsigned int regv = 0;

	/* disable port */
	mr(channel, swiId, hop, RIO_SWITCH_PORT_CTL1(port), &regv);
	regv |= 0x00800000;
	mw(channel, swiId, hop, RIO_SWITCH_PORT_CTL1(port), regv);

	switch (width) {					
	case 1: /* 1x模式 强制成单通道�?�? */
		mr(channel, swiId, hop, RIO_SWITCH_PORT_CTL1(port), &regv);
		regv |= 0x02000000;
		mw(channel, swiId, hop, RIO_SWITCH_PORT_CTL1(port), regv);
		break;
	case 2: /* 2x */
		mr(channel, swiId, hop, RIO_SWITCH_PORT_CTL1(port), &regv);
		regv |= 0x05000000;
		mw(channel, swiId, hop, RIO_SWITCH_PORT_CTL1(port), regv);
		break;
	case 4: /* 4x */
		mr(channel, swiId, hop, RIO_SWITCH_PORT_CTL1(port), &regv);
		regv |= 0x06000000;
		mw(channel, swiId, hop, RIO_SWITCH_PORT_CTL1(port), regv);
		break;
	default :
		printf("\r\n 参数错�??.�?�?�?1,2,4 \n");
		return ERROR;
	}

	usleep(5 * 1000);
	
	/* enable port */
	mr(channel, swiId, hop, RIO_SWITCH_PORT_CTL1(port), &regv);
	regv &= 0xFF7FFFFF;
	mw(channel, swiId, hop, RIO_SWITCH_PORT_CTL1(port), regv);
	return OK;
}

void srioInit(unsigned short channel)
{
    int i = 0;

        printf("channel : %d\n", channel);
        if(rioCheckLocalPort(channel) == ERROR){
		return ;
	}	
    printf("\n");

	rioScan(channel);

//	if(runSrioLinkTsk(channel) == ERROR){
//		return;
//	}
}
