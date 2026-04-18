#ifndef _SWI_API_H_
#define _SWI_API_H_

#if defined(__cplusplus)
extern "C" 
{
#endif

struct idPool{
    int id;
    int inUse;
};

/*
*本函数功能是确保本地端口正常.
*	1.调用此函数前请确认交换机的复位操作是端口复位(前面I2C设置);
*	2.要保证本端口和对方端口之间的ACKID同步,目前是使用复位的方式;
*	3.再检查本地端口是否link正常
*/
int rioCheckLocalPort(int channel);

/* 设置全局路由表,直接设置模式 */
int rioSwiSetRoute_D(unsigned short channel, unsigned short swId, unsigned short hop, unsigned short rioid, unsigned short routePort);
int rioSwiGetRoute_D(unsigned short channel, unsigned short swId, unsigned short hop, unsigned short rioid, unsigned int *rPort);
/* 设置端口路由表,直接设置模式 */
int rioSwiSetPortRoute_D(unsigned short channel, unsigned short swId, unsigned short hop, int loaclId, int srcPort, int targetId, int targetPort);

/*
*清除端口lockout状态并将输入输出使能打开
*/
int rioSwiPortEnable(unsigned short channel, unsigned short rioid, unsigned short hop, int port);

/*
*获取交换机端口状态
*	交换机有3种状态:没有link, 端口正常, link-ok但端口有错误
*返回值:
*		1 -link-down
*		2 -link-ok
*		3 -link-err,但端口异常需要做端口恢复
*		-1 -这个节点维护包访问失败
*/
int rioSwiPortStatus(unsigned short channel, unsigned int rioId, unsigned int hop, unsigned int port, int pri, int *r158);

/*
*先输出协议复位对端,然后再复位自己rioip--能有效清除端口的错误状态
*  ---注意,如果对方是nms1800可能会复位整个交换机
*/
int p2sRioOutputRst(int channel);

/*********************************************************************
*函数功能: 交换机端口复位
*			这个函数会复位本端和对端端口,清除端口的错误状态
*函数参数: hop,到达本级跳数
*			swiId,一级hop中可能有很多个交换机
*			port,要复位的交换机端口
*/
int rioSwiPortReset(unsigned short channel, unsigned short swiId, unsigned char hop, unsigned int port);

int rioSwiSerdesShow(unsigned short channel, int rioid, int hop);
unsigned char rioSwiSerdesCheck(unsigned short channel, int rioid, int hop, int priFlag);

struct nms1800_port_map* lane2PortMapping(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned int port);


/* RIO扫链函数
 * channel: pcie转srio使用的通道号. K7上只有两路接了交换芯片 
 */
int rioScan(int channel);
int runSrioLinkTsk(int channel);
void *monitorSwiPortTsk(int *channel);
void rioShowLinkStatus(unsigned short channel);

#if defined(__cplusplus)
}
#endif
#endif
