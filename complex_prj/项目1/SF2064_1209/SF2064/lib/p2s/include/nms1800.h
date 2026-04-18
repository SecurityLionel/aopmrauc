#ifndef _NMS1800_H_
#define _NMS1800_H_

#if defined(__cplusplus)
extern "C" 
{
#endif

#include "rio-common.h"

/******************************** nms1800寄存器 ********************************/

#define RIO_ROUTE_DEST_ID 				(0x70)
#define RIO_ROUTE_PORT_NUM 				(0x74)

#define NMS1800_PORT_CTL1_REG(PORT)		(0x15C+0x20*PORT) /* Port {0..17} Operations Register */
#define NMS1800_PORT_GENERAL_REG		(0x13C)

#define PLL_Control1_CSR(pll) 			(0xff0000 + 0x10 * (pll))
#define PLL_CTRL1_PWR_DOWN 				(0x02)
#define PLL_CTRL1_DIV_MASK 				(0x01)
#define PLL_CTRL1_DIV_SEL_3_6G 			(0x01)
#define PLL_CTRL1_DIV_SEL_1_2_5G 		(0x00)
#define PLL_Control2_CSR(pll) 			(0xff0000 + 0x10 * (pll) + 4)
#define LANE_CTRL_CSR(lane) 			(0xff8000 + 0x100 * (lane))

#define DEVICE_CONTRL_1 				(0xf2000c)	/* 设备可控制寄存器 */
#define DEVICE_SOFT_RESET 				(0xf20040)	/* 交换机软复位 */
#define DEVICE_RESET_CONTROL 			(0xf20300)	/* 交换机功能复位 */

#define DEV_CTRL_1_RESET_PORT_ONLY 		(1)

#define QUAD_CONFIG_CSR 				(0xf20200) /* 象限寄存器 */


/* 端口计数功能 */
#define NMS1800_OPERATIONS_REG(PORT)			(0xF40004+0x100*PORT) /* 发包前打开端口计数功能 */
#define NMS1800_SPEC_ERR_DET_REG(PORT)			(0xF40008+0x100*PORT) /* 错误探测寄存器 */
#define NMS1800_VC0_PA_TX_CNTR_REG(PORT)		(0xF40010+0x100*PORT) /* TX ACK */
#define NMS1800_NACK_TX_CNTR_REG(PORT)			(0xF40014+0x100*PORT) /* TX NACK */
#define NMS1800_VC0_RTRY_TX_CNTR_REG(PORT)		(0xF40018+0x100*PORT) /* TX retry */
#define NMS1800_PACKET_TX_CNT(PORT)				(0xF4001C+0x100*PORT) /* TX pack */
#define NMS1800_VC0_CPB_TX_CNTR(PORT)			(0xF4004C+0x100*PORT) /* TX输出缓存溢出计数 */
#define NMS1800_VC0_TX_DROP_CNTR(PORT)			(0xF40068+0x100*PORT) /* 端口TX发送丢包计数 */
#define NMS1800_VC0_PA_RX_CNTR(PORT)			(0xF40040+0x100*PORT) /* RX ACK  */
#define NMS1800_NACK_RX_CNTR(PORT)				(0xF40044+0x100*PORT) /* RX NACK  */
#define NMS1800_VC0_RTRY_RX_CNTR(PORT)			(0xF40048+0x100*PORT) /* RX retry */
#define NMS1800_VC0_PKT_RX_CNTR(PORT)			(0xF40050+0x100*PORT) /* RX pack */
#define NMS1800_VC0_RX_DROP_CNTR(PORT)			(0xF40064+0x100*PORT) /* 端口RX接收丢包计数 */
#define NMS1800_TTL_CNT(PORT)					(0xF4006C+0x100*PORT) /* TTL丢包 */


/* 端口计数功能 */
//#define NMS1800_OPERATIONS_REG(PORT)			(0xF40004+0x100*PORT) /* Port {0..17} Operations Register */
#define NMS1800_ERROR_DETECT_REG(PORT)			(0xF40008+0x100*PORT) /* Port {0..17} Implementation Specific Error Detect Register */
#define NMS1800_ERROR_ENABLE_REG(PORT)			(0xF4000c+0x100*PORT) /* Port {0..17} Implementation Specific Error Rate Enable Register  */
#define NMS1800_ACK_TX_CNT(PORT)				(0xF40010+0x100*PORT) /* PORT_{0..17}_VC0_PA_TX_CNTR */
#define NMS1800_NACK_TX_CNT(PORT)				(0xF40014+0x100*PORT) /* PORT_{0..17}_NACK_TX_CNTR */
#define NMS1800_RETRY_TX_CNT(PORT)				(0xF40018+0x100*PORT) /* PORT_{0..17}_VC0_RTRY_TX_CNTR */
//#define NMS1800_PACKET_TX_CNT(PORT)				(0xF4001C+0x100*PORT) /* Port {0..17} VC0 Packets Transmitted Counter Register */
#define NMS1800_TRACE_MATCH_COUNTER_VALUE_0_CNT(PORT)				(0xF40020+0x100*PORT) /* Port {0..17} VTrace Match Counter Value 0 Register */
#define NMS1800_TRACE_MATCH_COUNTER_VALUE_1_CNT(PORT)				(0xF40024+0x100*PORT) /* Port {0..17} Trace Match Counter Value 1 Register */
#define NMS1800_TRACE_MATCH_COUNTER_VALUE_2_CNT(PORT)				(0xF40028+0x100*PORT) /* Port {0..17} Trace Match Counter Value 2 Register */
#define NMS1800_TRACE_MATCH_COUNTER_VALUE_3_CNT(PORT)				(0xF4002C+0x100*PORT) /* Port {0..17} Trace Match Counter Value 3 Register */
#define NMS1800_FILTER_MATCH_COUNTER_VALUE_0_CNT(PORT)				(0xF40030+0x100*PORT) /* Port {0..17} Filter Match Counter Value 0 Register */
#define NMS1800_FILTER_MATCH_COUNTER_VALUE_1_CNT(PORT)				(0xF40034+0x100*PORT) /* Port {0..17} Filter Match Counter Value 1 Register */
#define NMS1800_FILTER_MATCH_COUNTER_VALUE_2_CNT(PORT)				(0xF40038+0x100*PORT) /* Port {0..17} Filter Match Counter Value 2 Register */
#define NMS1800_FILTER_MATCH_COUNTER_VALUE_3_CNT(PORT)				(0xF4003C+0x100*PORT) /* Port {0..17} Filter Match Counter Value 3 Register */
#define NMS1800_ACK_RX_CNT(PORT)				(0xF40040+0x100*PORT) /* PORT_{0..17}_VC0_PA_RX_CNTR */
#define NMS1800_NACK_RX_CNT(PORT)				(0xF40044+0x100*PORT) /* PORT_{0..17}_NACK_RX_CNTR */
#define NMS1800_RETRY_RX_CNT(PORT)				(0xF40048+0x100*PORT) /* PORT_{0..17}_VC0_RTRY_RX_CNTR */
//#define NMS1800_NACK_RX_CNT(PORT)				(0xF4004C+0x100*PORT) /* PORT_{0..17}_NACK_RX_CNTR */
#define NMS1800_PACKET_RX_CNT(PORT)				(0xF40050+0x100*PORT) /* Port {0..17} VC0 Packets Received Counter Register */
#define NMS1800_VC0_REC_DROP_CNT(PORT)			(0xF40064+0x100*PORT) /* Port {0..17} VC0 Received Packets Dropped Counter Register */
#define NMS1800_VC0_TX_DROP_CNT(PORT)			(0xF40068+0x100*PORT) /* Port {0..17} VC0 Transmitted Packets Dropped Counter Register */
#define NMS1800_PACKET_TTL_CNT(PORT)			(0xF4006C+0x100*PORT) /* PORT_{0..17}_VC0_RTRY_RX_CNTR */
#define NMS1800_CRC_LIMIT_PACKETS_CNT(PORT)			(0xF40070+0x100*PORT) /* PORT_{0..17}_VC0 CRC Limit Packets Dropped Counter Register */
#define NMS1800_BCAST_DEV_RTE_TABLE(ID) 		(0xE00000+0x4*ID)

/**********************************************************************************/


/* FPGA扩展I2C访问nms1800 */
#define FPGA_NMS1800_WR_EN			0x0000		/* 写使能 */
#define FPGA_NMS1800_WR_REG 		0x0004		/* 写寄存器地址 */
#define FPGA_NMS1800_WR_DATA 		0x0008		/* 写入的数据 */
#define FPGA_NMS1800_RD_EN 			0x000c		/* 读使能 */
#define FPGA_NMS1800_RD_REG 		0x0010		/* 读寄存器地址 */
#define FPGA_NMS1800_RD_VAILD 		0x0014		/* 读数据有效:1有效 */
#define FPGA_NMS1800_RD_DATA 		0x0018		/* 读数据 */
#define FPGA_NMS1800_STATUS 		0x001c		/* 状态寄存器: 1 busy,0 no busy */


/* nms1800端口信息结构 */
struct nms1800_port_map {
    signed char pll;		/* pll号 */
    signed char width;      /* 端口宽度1x/2x/4x */
    signed char port;       /* 端口号 */
    signed char lane;       /* 起始lane编号 */
};

struct nms1800_quadrant_map {
    struct nms1800_port_map map[5];
};

/* global variables */
#define QUADRANT_NUM 				4	/* quad */
#define QUADRENT_SEL_NUM 			4	/* 每个quadrand最多有4种配置方案,2bit */
#define QUADRENT_MAX_PORT_NUM 		5	/* 每种配置方案,最多有5种端口配置 */

/*
*对nms1800配置ibert测试
*	可以配置单lane
*	speed: 1-1.25G,2-2.5G,3-3.125G,5-5G,6-6.25G
*/
void rioSwiIbert(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned char speed, unsigned int pll, unsigned int lane);

/*
*获取交换机某端口速度
*	return >=0:端口的当前速度 ERROR:无该端口
*/
SRIO_SPEED_T rioSwiGetPortSpeed(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned int port);
/* 
*设置端口速度
*	pSwiEp 	控制器ID
*	port	端口号
*	speed 	速度 
*	return 	OK:成功 <0:失败  
*/
int rioSwiSetPortSpeed(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned int port, SRIO_SPEED_T speed);
/*
*设置交换机端口线速率并清除端口错误状态
*/
int rioSwiChangeSpeedAndClean(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned int port, SRIO_SPEED_T speed);

/*
*获取端口宽度
*	返回值: 4-4x 2-2x 1-1x
*/
int rioSwiGetPortWidth(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned int port);
/*
*设置端口宽度
*/
int rioSwiSetPortWidth(unsigned short channel, unsigned int swiId, unsigned int hop, unsigned int port, unsigned char width);

/*********************************************************************
*函数功能: 交换机端口复位
*			这个函数会复位本端和对端端口,清除端口的错误状态
*函数参数: hop,到达本级跳数
*			swiId,一级hop中可能有很多个交换机
*			port,要复位的交换机端口
*/
int rioSwiPortReset(unsigned short channel, unsigned short swiId, unsigned char hop, unsigned int port);

#if defined(__cplusplus)
}
#endif

#endif

