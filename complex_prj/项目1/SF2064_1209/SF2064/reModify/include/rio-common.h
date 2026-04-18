#ifndef _RapidIO_COMMON_H_
#define _RapidIO_COMMON_H_

#if defined(__cplusplus)
extern "C"
{
#endif

#define _GNU_SOURCE

#include <fcntl.h>
#include <pthread.h>
#include <semaphore.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/select.h>
#include <sys/time.h>
#include <termios.h>
#include <unistd.h>
#include <sched.h>
#include <stdint.h>
#include <sys/sysinfo.h>
#include <pthread.h>

#define INVALID_ID (0xDF) /* 无效的路由 */
#define MAX_RIOID (0x9F)  /* 节点设备路由最大值小于0xA0 */

#define RIODEV_DUMMY_ONLINE (0x10) /* 节点设备虚拟在线 */

/* RIO节点状态 */
#define RIO_ONLINE (1)	/* RIO在线标志 */
#define RIO_OFFLINE (0) /* RIO不在线标志 */

#define RIO_NODE_NORMAL (0)	 /* RIO节点正常 */
#define RIO_ERR_NOLINK (1)	 /* RIO节点无link */
#define RIO_NODE_LINKOK (2)	 /* RIO节点linkup且无异常 */
#define RIO_ERR_ABNORMAL (3) /* RIO节点linkup但端口异常 */
#define RIO_ERR_NOLGCID (4)	 /* RIO节点无逻辑id */

#define SW_DEV (0)
#define EP_DEV (1)			/* ep设备 */
#define HOST_RIOID (1)		/* 主设备的rioid是0x1 */
#define ROOTSW_RIOID (0xe0) /* rootSwitch的rioid是0xe0 */
#define MULT_RIOID (0xDF)	/* 组播的rioid从0xDF开始 */

#define MAX_RMT_HOP (5) /* 系统中最大的hop值 */

/* 节点设备DID */
#define RIO_DEVID_A7 (0x0170000e)  /* Artix-7 */
#define RIO_DEVID_K7 (0x0270000e)  /* Kintex-7 */
#define RIO_DEVID_V7 (0x0370000e)  /* Virtex-7 */
#define RIO_DEVID_Z7 (0x0480000e)  /* Zynq-7000 */
#define RIO_DEVID_KU (0x0285000e)  /* Kintex UltraScale */
#define RIO_DEVID_VU (0x0385000e)  /* Virtex UltraScale */
#define RIO_DEVID_ZUP (0x0485000e) /* Zynq UltraScale+ */
#define RIO_DEVID_KUP (0x0585000e) /* Kintex UltraScale+ */
#define RIO_DEVID_VUP (0x0685000e) /* Virtex UltraScale+ */

#define RIO_DEVID_M6678 (0x07170616)  /* 国产飞腾6678 */
#define RIO_DEVID_TSI721 (0x80ab0038) /* tsi721和国产B0400 */

#define RIO_DEVID_NMS1800 (0x08731800) /* 国产1800 */
#define RIO_DEVID_SM578 (0x00000038)   /* sm578 */

#define RIO_DEVID_TSI1848 (0x03740038) /* tsi1848 */
#define RIO_DEVID_TSI1616 (0x03790038) /* tsi1616 */
#define RIO_DEVID_CPS1432 (0x03750038) /* CPS1432 */

#define CHECK_RIOID_VALID(ID)                 \
	do                                        \
	{                                         \
		if ((ID >= MAX_RIOID) || (ID == 0x0)) \
		{                                     \
			return ERROR;                     \
		}                                     \
	} while (0)

/* rapid IO processing element features CAR */

/* switch port infomation CAR */
#define RIO_SWITCH_PORT_INFO 0x14
/* source operations CAR */
#define RIO_SRC_OPR 0x18
/* destination operation CAR */
#define RIO_DEST_OPR 0x1C

/* Command and Status Registers (CSRs) */
#define RIO_HOST_BASE_DEVICEID 0x60
#define RIO_HOST_BASE_DEVICEID_LOCK 0x68

#define RIO_ROUTE_DEST_ID 0x70
#define RIO_ROUTE_PORT_NUM 0x74
#define RIO_PORT_MAINTENANCE_BLOCK_HEAD 0x100

#define RIO_MCAST_MASK_PORT_CSR 0x80
#define RIO_MCAST_ASS_SELE_CSR 0x84
#define RIO_MCAST_ASS_OPERA_CSR 0x88

#define RIO_DEV_ID_CAR (0x000000)
#define RIO_PROCESS_ELEMENT_FEATURE (0x000010)
#define RIO_SWITCH_PORT_INF_CAR (0x000014)
#define RIO_SRC_OPS_CAR (0x000018)
#define RIO_BASE_ID_CSR (0x000060)
#define RIO_HOST_BASE_DEVID_LOCK (0x000068)
#define RIO_COMPONENT_TAG_CSR (0x00006C)
#define RIO_SWITCH_RTE_DESTID (0x000070)
#define RIO_SWITCH_RTE_PORT (0x000074)
#define RIO_SWITCH_RTE_PORT_SELECT (0x010070)

#define RIO_PORT_GEN_CTRL_CSR (0x00013C)

#define RIO_SWITCH_LINK_MAINT_REQUEST(p) (0x000140 + 0x20 * (p))
#define RIO_SWITCH_PORT_ACKID(p) (0x000148 + 0x20 * (p))
#define RIO_SWITCH_ERR_STAT_CSR(p) (0x000158 + 0x20 * (p))
#define RIO_SWITCH_PORT_CTL1(p) (0x00015c + 0x20 * (p))
#define RIO_SWITCH_PORT_DEVICE_ROUTE(p, d) (0xe10000 + 0x1000 * (p) + 0x4 * (d))
#define RIO_SWITCH_BCAST_DEVICE_ROUTE(d) (0xe00000 + 0x4 * (d))

// Roy Add for Switch lane speed configuration usage
#define CLOSE_DEBUG_LOG
#define RIO_SWITCH_QUAD_CFG (0xF20200)
#define RIO_TOTAL_PORT_CPS1848 (0x12)
#define RIO_DEVICE_ID_CPS1848 (0x0374)
#define RIO_DEVICE_ID_CPS1432 (0x0375)
#define RIO_SWITCH_PLL_CTL(pll_num) (0xFF0000 + 0x10 * (pll_num))
#define RIO_SWITCH_LANE_CTL(lane_num) (0xFF8000 + 0x100 * (lane_num))
#define RIO_SWITCH_DEVICE_RESET_CTL (0xF20300)

/* Broadcast Multicast Mask Register */
#define RIO_SWITCH_BCAST_MULTICAST_MASK(m) (0xF30000 + 0x4 * (m))
#define RIO_SWITCH_PORT_MULTICAST_MASK(p, m) (0xF38000 + 0x100 * (p) + 0x4 * (m))

#define RIO_PORT_N_MNT_REQ_CSR(x) (0x0040 + x * 0x20) /* 0x0002 */
#define RIO_MNT_REQ_CMD_RD 0x03						  /* Reset-device command */
#define RIO_MNT_REQ_CMD_IS 0x04						  /* Input-status command */
#define RIO_PORT_N_MNT_RSP_CSR(x) (0x0044 + x * 0x20) /* 0x0002 */
#define RIO_PORT_N_MNT_RSP_RVAL 0x80000000			  /* Response Valid */
#define RIO_PORT_N_MNT_RSP_ASTAT 0x000007e0			  /* ackID Status */
#define RIO_PORT_N_MNT_RSP_LSTAT 0x0000001f			  /* Link Status */
#define RIO_PORT_N_ACK_STS_CSR(x) (0x0048 + x * 0x20) /* 0x0002 */
#define RIO_PORT_N_ACK_CLEAR 0x80000000
#define RIO_PORT_N_ACK_INBOUND 0x3f000000
#define RIO_PORT_N_ACK_OUTSTAND 0x00003f00
#define RIO_PORT_N_ACK_OUTBOUND 0x0000003f
#define RIO_PORT_N_ERR_STS_CSR(x) (0x0058 + x * 0x20)
#define RIO_PORT_N_CTRL1_CSR(x) (0x005c + x * 0x20)
#define RIO_PORT_N_CTRL2_CSR(x) (0x0054 + x * 0x20)
#define RIO_PORT_N_ERR_STS_PW_OUT_ES 0x00010000 /* Output Error-stopped */
#define RIO_PORT_N_ERR_STS_PW_INP_ES 0x00000100 /* Input Error-stopped */
#define RIO_PORT_N_ERR_STS_PW_PEND 0x00000010	/* Port-Write Pending */
#define RIO_PORT_N_ERR_STS_PORT_ERR 0x00000004
#define RIO_PORT_N_ERR_STS_PORT_OK 0x00000002
#define RIO_PORT_N_ERR_STS_PORT_UNINIT 0x00000001
#define RIO_PORT_N_CTL_PWIDTH 0xc0000000
#define RIO_PORT_N_CTL_PWIDTH_1 0x00000000
#define RIO_PORT_N_CTL_PWIDTH_4 0x40000000
#define RIO_PORT_N_CTL_P_TYP_SER 0x00000001
#define RIO_PORT_N_CTL_LOCKOUT 0x00000002
#define RIO_PORT_N_CTL_EN_RX_SER 0x00200000
#define RIO_PORT_N_CTL_EN_TX_SER 0x00400000
#define RIO_PORT_N_CTL_EN_RX_PAR 0x08000000
#define RIO_PORT_N_CTL_EN_TX_PAR 0x40000000
#define RIO_PORT_N_CTL_PORT_DISABLE 0x00800000

/* error recover */
#define RIO_SWITCH_ERROR_RATE_ENABLE(p) (0x1044 + 0x40 * (p))
#define RIO_SWITCH_ERROR_RATE_THRESHOLD(p) (0x106C + 0x40 * (p))
#define RIO_SWITCH_LANE_ERROR_RATE_ENABLE(l) (0xFF8010 + 0x100 * (l))

	typedef unsigned int uint32_t;
	typedef unsigned char uint8_t;

/*
 *SRIO维护模块寄存器
 *	SRIO维护模块除了RIO维护包以外,
 *	还包含了xilinx rio ip部分状态和调试寄存器
 */
#define RIO_MAINT_MKL_CODEH (0x0)	  /* 模块编码寄存器[15:8] */
#define RIO_MAINT_MKL_CODEL (0x1)	  /* 模块编码寄存器[7:0] */
#define RIO_MAINT_LOGIC_VERSION (0x2) /* 版本寄存器 */
#define RIO_MAINT_TEST_REG (0x3)	  /* 测试寄存器,默认0x55aa55aa写入后取反 */
#define RIO_MAINT_ADDR (0x12)		  /* 维护包地址 */
#define RIO_MAINT_WRDATA (0x16)		  /* 维护包写数据32bit */
#define RIO_MAINT_RDWR_EN (0x1A)	  /* 维护包读写操作. bit0写1,发送维护包; bit1,1-写操作0-读操作 */
#define RIO_MAINT_WREN (3)			  /* 维护包写使能 */
#define RIO_MAINT_RDEN (1)			  /* 维护包读使能 */
#define RIO_MAINT_RDDATA (0x1C)		  /* 维护包读数据32bit */
#define RIO_MAINT_STATUS (0x20)		  /* RO 维护包读状态寄存器. bit0置位,读完成标志;bit1置位,读错误标志*/
#define RIO_IPCORE_STATUS (0x22)	  /* RO xilinx-RIOIP状态. bit0-端口错误标志, \
										   bit1-端口译码错误标志,                \
										   bit2-8B/10B解码错误标志,                \
										   bit3-极性错误标志,                      \
										   bit4-idle2状态,                             \
										   bit5-idle状态,                              \
										   bit6~7-端口译码错误标志,              \
										   bit8-链路初始化完成标志,             \
										   bit9-端口初始化完成标志,             \
										   bit10-时钟锁定标志,                     \
										   bit11-srio工作lane标志:1表示工作在1 lane模式,0表示工作在非1 lane模式 */
#define RIO_DEVICE_ID (0x24)		  /* RO 当前SRIO的DEVICE ID, reg0x60 */
#define RIO_GTCFG0 (0x30)			  /* 调整收发器的参数.[3:0]:txdiffctrl发送摆幅,[8:4]:txprecursor预加重,[13:9]:txpostcursor去加重 */
#define RIO_GTCFG1 (0x31)			  /* 调整收发器的参数.[3:0]:txdiffctrl发送摆幅,[8:4]:txprecursor预加重,[13:9]:txpostcursor去加重 */
#define RIO_GTCFG2 (0x32)			  /* 调整收发器的参数.[3:0]:txdiffctrl发送摆幅,[8:4]:txprecursor预加重,[13:9]:txpostcursor去加重 */
#define RIO_GTCFG3 (0x33)			  /* 调整收发器的参数.[3:0]:txdiffctrl发送摆幅,[8:4]:txprecursor预加重,[13:9]:txpostcursor去加重 */
#define RIO_LOOPBACK (0x34)			  /* 收发器还回设置 */
#define RIO_SOFT_RST (0x40)			  /* 复位srio ip, 先写1再写0 */
#define RIO_LINK_RST (0x41)			  /* 先复位自己IP再向对端发送复位请求, 先写1再写0 */
#define RIO_DB_RXCNT (0xF0)			  /* 接收统计dollbell数量 */
#define RIO_MSG_RXCNT (0xF1)		  /* 接收统计message数量 */

/* P2S模块寄存器 */
#define P2S_MKL_CODEH (0x0)			 /* 模块编码寄存器[15:8] */
#define P2S_MKL_CODEL (0x1)			 /* 模块编码寄存器[7:0] */
#define P2S_LOGIC_VERSION (0x2)		 /* 版本寄存器 */
#define P2S_TEST_REG (0x3)			 /* 测试寄存器,默认0x55aa55aa写入后取反 */
#define P2S_MSG_RXADDR_L (0x10)		 /* 当前接收message缓存地址 */
#define P2S_MSG_RXADDR_H (0x11)		 /* 当前接收message缓存地址 */
#define P2S_MSG_RXID (0x12)			 /* 当前接收message目标ID */
#define P2S_MSG_FIFO_REN (0x13)		 /* 当前接收message info_fifo读使能 */
#define P2S_MSG_RXFIFO_STATUS (0x14) /* bit0,1-空,0-不空; bit1-接收fifo满; bit2-接收fifo中有数据 */
#define P2S_MSG_DATA_L (0x20)		 /* 发送message ddr缓存地址 */
#define P2S_MSG_DATA_H (0x21)		 /* 发送message ddr缓存地址 */
#define P2S_MSG_DSTID (0x22)		 /* 发送message目标ID */
#define P2S_MSG_FIFO_WEN (0x23)		 /* 发送message info_fifo写使能 */
#define P2S_MSG_TXFIFO_STATUS (0x24) /* bit0-发送fifo空;bit1-发送fifo满;bit2-发送fifo几乎空;bit3-发送fifo几乎满 */

/*  !!!!应该放到PCIe模块 */
#define PCIe_REQUESTER_ID (0x31) /* requester_id,pcie ep请求者id. RC扫描到的PCIe总线号 */
#define PCIe_COMPLETER_ID (0x32) /* completer_id,pcie ep完成者id. 一般为0 */

#define P2S_DOORBELL_DSTID (0x40)	 /* doolbell目标ID */
#define P2S_DOORBELL_INFO (0x41)	 /* doolbell信息 */
#define P2S_DOORBELL_REQ (0x42)		 /* doolbell发送请求,写1有效 */
#define P2S_DOORBELL_STATUS (0x43)	 /* bit0置位,发送完成标志;bit1置位,错误标志 */
#define P2S_MSG_RXBUFFER_INIT (0x50) /* 接收message缓存初始化地址 */
#define P2S_MSG_RXBUFFER_LEN (0x51)	 /* 接收message ddr初始化大小256*4KB*N, 这个值必须是0x100000的整数倍 */
#define P2S_MSG_RXBUFFER_EN (0x53)	 /* 初始化使能,写1再写0 */

#define P2S_INBOUND_ADDR_L (0xA0) /* 初始化本地inbound地址 */
#define P2S_INBOUND_ADDR_H (0xA1) /* 初始化本地inbound地址 */

#define P2S_MAP_SRIO2INB (0xD0) /* SRIO id映射本段inbound */

#define P2S_NWRITE_LADDR_L (0xB0) /* nwrite本地地址寄存器 */
#define P2S_NWRITE_LADDR_H (0xB1) /* nwrite本地地址寄存器 */
#define P2S_NWRITE_RADDR (0xB2)	  /* nwrite SRIO地址寄存器 */
#define P2S_NWRITE_SIZE (0xB3)	  /* nwrite 长度 */
#define P2S_NWRITE_INFO (0xB4)	  /* 低16bit为id. */
#define P2S_NWRITE_EN (0xB5)	  /* nwrite使能寄存器,1-使能 */
#define P2S_NWRITE_STATUS (0xB6)  /* nwrite状态寄存器. 1-正常,3-错误 fpga内部有超时机制 */

#define P2S_NREAD_LADDR_L (0xC0) /* nread本地地址寄存器 */
#define P2S_NREAD_LADDR_H (0xC1) /* nread本地地址寄存器 */
#define P2S_NREAD_RADDR (0xC2)	 /* nread SRIO地址寄存器 */
#define P2S_NREAD_SIZE (0xC3)	 /* nread长度 */
#define P2S_NREAD_INFO (0xC4)	 /* 低16bit为id. */
#define P2S_NREAD_EN (0xC5)		 /* nread使能寄存器,1-使能 */
#define P2S_NREAD_STATUS (0xC6)	 /* nread状态寄存器. 1-正常,3-错误 fpga内部有超时机制 */
#define P2S_SRC_ID (0xe0)		 /* src id */

#define SYS_TOP_BASE 0x00000
#define FPGA_VERSION 0x08
#define COMPILE_YEAR_H 0x80 /* 编译时间年寄存器[15:8] */
#define COMPILE_YEAR_L 0x84 /* 编译时间年寄存器[7:0] */
#define COMPILE_MONTH 0x88	/* 编译时间月寄存器 */
#define COMPILE_DAY 0x8C	/* 编译时间日寄存器 */
#define COMPILE_HOUR 0x90	/* 编译时间时寄存器 */
#define COMPILE_MINU 0x94	/* 编译时间分寄存器 */
#define COMPILE_SEC 0x98	/* 编译时间秒寄存器 */

	/* rapidIO的速度 */
	typedef enum
	{
		RIO_SPEED_UNKNOWN = 0, /* 0 未知速度 */
		RIO_SPEED_1_25G,	   /* 1 1.25Gbps */
		RIO_SPEED_2_5G,		   /* 2 2.5Gbps */
		RIO_SPEED_3_125G,	   /* 3 3.125Gbps */
		RIO_SPEED_5G = 5,	   /* 5 5Gbps */
		RIO_SPEED_6_25G = 6	   /* 6 6.25Gbps */
	} SRIO_SPEED_T;

	/* 标签寄存器0x6C结构体 */
	typedef union
	{
#ifdef BIG_END
		struct
		{
			unsigned int chipId : 4;
			unsigned int type : 4;
			unsigned int slotId : 6;
			unsigned int frameId : 4;
			unsigned int logicId : 12;
			unsigned int protocol : 2;
		} bit;
#else
	struct
	{
		unsigned int protocol : 2;
		unsigned int logicId : 12;
		unsigned int frameId : 4;
		unsigned int slotId : 6;
		unsigned int type : 4;
		unsigned int chipId : 4;
	} bit;
#endif
		unsigned int ctcsr;
	} reg6cUnion;

	/* 寄存器0x15c结构体 */
	typedef union
	{
		struct
		{
			unsigned int pwidth : 2;
			unsigned int init_pwidth : 3;
			unsigned int pwidth_ovrd : 3;
			unsigned int port_dis : 1;
			unsigned int outport_en : 1;
			unsigned int inport_en : 1;
			unsigned int res1 : 19;
			unsigned int port_lockout : 1;
			unsigned int port_type : 1;
		} bit;
		unsigned int reg15c;
	} reg15c_t;

	/**************************** 实现29所收发数据流程 ****************************/

	/* 门铃协议 */
	typedef union
	{
#ifdef BIG_END
		struct
		{
			unsigned short majChannel; /* 主通道号 */
			unsigned char minChannel;  /* 次通道号 */
			unsigned char bufIndex;	   /* buffer索引号 */
		} bit;
#else
	struct
	{
#if 0
            unsigned char bufIndex; 	  /* buffer索引号 */
            unsigned char minChannel;	  /* 次通道号 */
#else
		unsigned short bufIndex;
#endif
		//            unsigned short majChannel;    /* 主通道号 */
		unsigned char majChannel; /* 目的地址 */
		unsigned char srcId;
	} bit;
#endif
		unsigned int dbmsg;
	} db_prot;

	typedef void (*testRioDb_hook_t)(unsigned short srcid, unsigned short dstid, unsigned short dbVal);

#if defined(__cplusplus)
}
#endif

#endif
