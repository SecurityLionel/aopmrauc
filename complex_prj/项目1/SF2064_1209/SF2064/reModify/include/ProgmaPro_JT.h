#ifndef _PROGMAPRO_JT_H_
#define _PROGMAPRO_JT_H_
#include"CRC16.h"
#include"Typedef.h"
#include "p2sDevInfo.h"


//#define  BURN_VERSION		 (2)	//FPGA Load IP版本标示,综合目前使用V1版本，机载使用V2版本
//#define DSP_M6678            (1)
//#define   FMQL_DEV         (1)

//#define  MSB_FLAG  					//大端标识，打开即为大端，屏蔽则为小端
//#define  PROG_DEBUG

#ifndef  DSP_M6678
#define  HEAD_ADDR_OFFSET	(2)
#define  FLH_MAXTIMEOVER    (20000)
#else
#define  HEAD_ADDR_OFFSET	(4)
#define  FLH_MAXTIMEOVER    (1000000)
#endif

#define  PROGMA_CHAN_NUM    (1)
#define  MODULE_NUM     	(16)			//USER DEFINE
#define  EMIFBASEADDR   	(0x70000000)    //USER DEFINE
#define  MAX_FILE_LEN   	(0X2800000)     //40MB
#define  MAX_CHIP_NUM    	(4)
#define  PKT_DATA_LEN    	(1024)			//每包数据大小
#define  MAX_REP_LEN     	(1110)
#define  MAX_REP_PKTNUM    	(28062)


enum PRAGMA_PARA{
//命令码
        FLH_Get_SOFTV           	=0X0302,  		//软件版本（当前运行区）查询（0x0302）
        FLH_BURNDATA				=0X0304,		//数据固化加载 执行文件加载下发(0x0304)
        FLH_READ					=0X0305,		//数据读取 备份控制命令下发(0x0305)
        FLH_READ_STATUS_REP			=0X0306,		//备份文件接收状态回复
        FLH_GET_SOFTINFO      		=0X030A,  		//软件全部信息查询 (0x030A)
        FLH_SET_CONFIG				=0X030B,		//软件运行配置信息下发 (0x030B)
        FLH_GET_CONFIG       		=0X030C, 		//软件运行配置信息获取
        FLH_SET_VERNUM				=0X030D,		//软件版本数下发 (0x030D)
        FLH_CHANGE_VERSION			=0X030E,		//软件版本热切换命令下发
        //回复包
        FLH_Get_SOFTV_REP			=0X0382,		//软件版本（当前运行区）查询应答
        FLH_BURNDATA_REP			=0X0384,		//数据固化加载应答
        FLH_READ_REP				=0X0385,		//数据读取应答
        FLH_GET_SOFTINFO_REP		=0X038A,		//软件全部信息查询应答
        FLH_SET_CONFIG_REP			=0X038B,		//软件运行配置信息下发应答
        FLH_GET_CONFIG_REP    		=0X038C,    	//软件运行配置信息获取应答
        FLH_SET_VERNUM_REP			=0X038D,		//软件版本数下发应答
        FLH_CHANGE_VERSION_REP  	=0X038E,   		//软件版本热切换命令下发应答
        ///////////////////////
        FLH_IDLESTA			=0,			//空闲状态
        FLH_GETSOFTVSTA		,			//查询软件版本状态
        FLH_BURNSTA			,			//执行文件加载下发状态
        FLH_READSTA			,			//读取状态
//	FPGA_READREPSTA		,			//备份文件接收状态回复
        FLH_GETINFOSTA	,				//查询软件信息状态（全部信息）
        FLH_SETCFGSTA,     				//设置运行配置参数
        FLH_GETCFGSTA,    				//获取运行配置参数
        FLH_SETVNUMSTA,   				//版本数下发
        FLH_CHGEVSTA,   				//版本热切换

        ////
        FLH_WORKING = 0,   		//Flash操作未结束
        FLH_OVERTIME,      		////Flash应答超时
        FLH_BURNFILESEQERR,    	//FLASH 固化数据备份文件序号错误
        FLH_BURNRECVERR	,		//Flash固化数据接收失败
        FLH_BURNSEQERR,    		//Flash固化数据报文序列号错误    （固化序列号与回复中的序列号不一致）
        FLH_READFILESEQERR,    	//FLASH 读取数据备份文件序号错误
        FLH_READSEQERR,			//FLASH 读取数据当前报文序号错误
        FLH_READCRCERR, 		//FLASH 读取数据crc校验错误
        FLH_OTHERERR,
        FLH_OK,   				//FLASH 操作成功  9
};




#pragma pack(1)

//数据包格式
typedef struct
{
        WORD StartSign;				//起始码 0x7E7E
        WORD dataLen;				//数据包长度,起始码至结束码长度
        WORD sourceaddr;			//源地址
        WORD targetaddr;			//目的地址
        WORD pkgNum;				//子包数目
        WORD pkgIndex;				//子包序号
        WORD code;					//数据包命令编码
        WORD data[0];				//数据流
        WORD chksum;				//校验码，范围(起始码~data)CRC采用WORD和校验
        WORD endSign;				//结束码 0x0A0D
}FLASH_MSG;

typedef struct{
        WORD  ChipNum;   			//模块内部FPGA芯片个数,目前最多4个
        WORD  FpgaBlockInfo[4];
}FPGA_INFO;

//软件版本查询   0x0302
typedef struct
{
        WORD  Sequence[2];    		//流水号，默认0
        WORD  GTX;    				//GTX号。其中预处理模块该字段为0
        WORD  subMode[2];   		//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        WORD  ModuleID;   			//模块ID号（CAN ID号）
#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  bak;					//备份：填0。
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  bak;					//备份：填0。
        #endif
#endif
        WORD  Reasvered;

}Prog_GetREQ;

//版本当前运行区信息上报0x0382
//最多16个模块，一个模块最多4片FPGA芯片
typedef struct
{
        WORD  Sequence[2];    		//流水号，默认0
        WORD  GTX;    				//GTX号。其中预处理模块该字段为0
        WORD  subMode[2];   		//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        WORD  ModuleID;   			//模块ID号（CAN ID号）

#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  bak;					//备份：填0。
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  bak;					//备份：填0。
        #endif
#endif
        WORD  ChipNum;   			//模块内部FPGA芯片个数,目前最多4个
        WORD  FpgaBlockInfo[0];
}SOFT_VERSION_REP;

//
typedef struct{
#ifdef MSB_FLAG
        BYTE  LoadModule;    		//	1 = 加载至flash空间	2 = 直通加载
        BYTE  ChipLocation;   		//	1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
#else
        BYTE  ChipLocation;   		//	1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  LoadModule;    		//	1 = 加载至flash空间	2 = 直通加载
#endif
        WORD  LoadFileSeq;			//其中高字节表示为芯片号，低字节表示版本号（因为一个芯片内可以存储多个执行版本）
        WORD  LoadDataSeq;   		//此字段回填子包序号（回填加载下发的报文序列号）。1~65535有效。
        BYTE  VesionInfo[44];		//版本信息
}BurnConfig;


//执行文件加载下发(0x0304)
//FLASH固化
//定长1024
typedef struct
{
        WORD  Sequence[2];    		//流水号，默认0
        WORD  GTX;    				//GTX号。其中预处理模块该字段为0
        WORD  subMode[2];   		//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        WORD  ModuleID;   			//模块ID号（CAN ID号）
#if 1
        BurnConfig m_BurnConfig;
#else
#ifdef MSB_FLAG
        BYTE  LoadModule;    		//	1 = 加载至flash空间	2 = 直通加载
        BYTE  ChipLocation;   		//	1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
#else
        BYTE  ChipLocation;   		//	1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  LoadModule;    		//	1 = 加载至flash空间	2 = 直通加载
#endif
        WORD  LoadFileSeq;   		//其中高字节表示为芯片号，低字节表示版本号（因为一个芯片内可以存储多个执行版本）
        WORD  LoadDataSeq;   		//此字段回填子包序号（回填加载下发的报文序列号）。1~65535有效。
        BYTE  VesionInfo[44];		//
#endif
        WORD  DataLen[2];   		//主要指数据内容的长度   1024,按页下发
        WORD  Data[0];
        WORD  DataCRC;
}BinFile_Send_REQ;

//执行文件加载接收状态回复(0x0384)
typedef struct
{
        WORD  Sequence[2];    		//流水号，默认0
        WORD  GTX;    				//GTX号。其中预处理模块该字段为0
        WORD  subMode[2];   		//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        WORD  ModuleID;   			//模块ID号（CAN ID号）
#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  LoadModule;			//	1 = 加载至flash空间	2 = 直通加载
        BYTE  ChipLocation; 		//	1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//	1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  LoadModule;			//	1 = 加载至flash空间	2 = 直通加载
        #endif
#endif
        WORD  LoadFileSeq;   		//其中高字节表示为芯片号，低字节表示版本号（因为一个芯片内可以存储多个执行版本）
        WORD  LoadDataSeq;   		//此字段回填子包序号（回填加载下发的报文序列号）。1~65535有效。
        WORD  LoadDataRecvStatus;	//1 = 接收成功； 2 = 接收失败
}BinFile_Send_REP;


//备份控制命令下发(0x0305)
//读取flash数据
//1)cpu备份控制命令下发->fpga
//2)fpga文件数据上传（0x3085）-<cpu)
//3)cpu备份文件接收状态回复(0x0306) ->fpga
typedef struct
{
        WORD  Sequence[2];    	//流水号，默认0
        WORD  GTX;    			//GTX号。其中预处理模块该字段为0
        WORD  subMode[2];   	//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        WORD  ModuleID;   		//模块ID号（CAN ID号）
#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  bak;					//备份：填0。
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  bak;					//备份：填0。
        #endif
#endif
        WORD  FileCode;  		//备份码     高字节表示芯片号，低字节表示芯片上的版本号
}BinFile_Read_REQ;

//备份文件上传(0x0385)
//定长1024
typedef struct
{
        WORD  Sequence[2];    	//流水号，默认0
        WORD  GTX;    			//GTX号。其中预处理模块该字段为0
        WORD  subMode[2];   	//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        WORD  ModuleID;   		//模块ID号（CAN ID号）
#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  bak;					//备份：填0。
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  bak;					//备份：填0。
        #endif
#endif
        WORD  FileSeq;   		//其中高字节表示为芯片号，低字节表示版本号（因为一个芯片内可以存储多个执行版本
        WORD  PktSeq; 			//子包序号，即当前报文的序号。1~65535有效
        BYTE  VersionInfo[44];  //
        WORD  DataLen[2] ;  	//数据内容长度  1024--按页读取
        BYTE  Data[0];
        WORD  DataCRC;

}BinFile_Read_REP;


//  备份文件接收状态回复(0x0306)
typedef struct
{
        WORD  Sequence[2];    	//流水号，默认0
        WORD  GTX;    			//GTX号。其中预处理模块该字段为0
        WORD  subMode[2];   	//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        WORD  ModuleID;   		//模块ID号（CAN ID号）
#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  bak;					//备份：填0。
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  bak;					//备份：填0。
        #endif
#endif
        WORD  FileSeq;   		//其中高字节表示为芯片号，低字节表示版本号（因为一个芯片内可以存储多个执行版本
        WORD  PktSeq; 			//子包序号，即当前报文的序号。1~65535有效
        WORD  RecvStatus; 		//0--无效  1--当前报文接收成功  2--当前报文接收失败
}BinFile_Read_Status_REP;


//软件全部信息查询 (0x030A)
typedef struct
{
        BYTE  Sequence[4];    	//流水号，默认0
        BYTE  GTX[2];    		//GTX号。其中预处理模块该字段为0
        BYTE  subMode[4];   	//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        BYTE  ModuleID[2];   	//模块ID号（CAN ID号）
#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  bak;					//备份：填0。
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  bak;					//备份：填0。
        #endif
#endif
        BYTE  Reasvered[2];
}SoftAllInfo_REQ;


//软件全部信息上报 (0x038A)
typedef struct
{
        WORD  Sequence[2];    		//流水号，默认0
        WORD  GTX;    				//GTX号。其中预处理模块该字段为0
        WORD  subMode[2];   		//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        WORD  ModuleID;   			//模块ID号（CAN ID号）
#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  bak;					//备份：填0。
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  bak;					//备份：填0。
        #endif
#endif
        WORD  ChipNum;
        BYTE  FpgaVer[0];

}SoftAllInfo_REP;


//  软件运行配置信息下发 (0x030B)
typedef struct
{
        WORD StartSign; 			//起始码 0x7E7E
        WORD dataLen;				//数据包长度,起始码至结束码长度
        WORD sourceaddr;			//源地址
        WORD targetaddr;			//目的地址
        WORD pkgNum;				//子包数目
        WORD pkgIndex;				//子包序号
        WORD code;					//数据包命令编码

        WORD  Sequence[2];    		//流水号，默认0
        WORD  GTX;    				//GTX号。其中预处理模块该字段为0
        WORD  subMode[2];   		//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        WORD  ModuleID;   			//模块ID号（CAN ID号）
#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  bak;					//备份：填0。
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  bak;					//备份：填0。
        #endif
#endif
        WORD  ChipNum;
        BYTE  Fpga1Config[0];
        WORD chksum;				//校验码，范围(起始码~data)CRC采用WORD和校验
        WORD endSign;				//结束码 0x0A0D
}SoftConfig_Set_REQ;

//

typedef struct{
        WORD  ChipNum;
        DWORD FpgaConfig[0];		//没片FPGA站4Byte，0x00010001--标示第1片版本1
}SetConfig;
//软件运行配置信息下发应答 (0x038B)
typedef struct
{

        BYTE  Sequence[4];    		//流水号，默认0
        BYTE  GTX[2];    			//GTX号。其中预处理模块该字段为0
        BYTE  subMode[4];   		//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        BYTE  ModuleID[2];   		//模块ID号（CAN ID号）
#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  bak;					//备份：填0。
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  bak;					//备份：填0。
        #endif
#endif
        BYTE  Reasvered[2];
}SoftConfig_Set_REP;


//软件运行配置信息获取 (0x030C)
typedef struct
{
        BYTE  Sequence[4];    		//流水号，默认0
        BYTE  GTX[2];    			//GTX号。其中预处理模块该字段为0
        BYTE  subMode[4];   		//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        BYTE  ModuleID[2];   		//模块ID号（CAN ID号）
#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  bak;					//备份：填0。
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  bak;					//备份：填0。
        #endif
#endif
        BYTE  Reasvered[2];
}SoftConfig_Get_REQ;

// 软件运行配置信息上报 (0x038C)
typedef struct
{
        WORD  Sequence[2];    		//流水号，默认0
        WORD  GTX;    				//GTX号。其中预处理模块该字段为0
        WORD  subMode[2];   		//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        WORD  ModuleID;   			//模块ID号（CAN ID号）
#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  bak;					//备份：填0。
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  bak;					//备份：填0。
        #endif
#endif
        WORD  ChipNum;
        BYTE  FpgaConfig[0];

}SoftConfig_Get_REP;

//  软件版本数下发 (0x030D)
typedef struct
{
        BYTE  Sequence[4];    		//流水号，默认0
        BYTE  GTX[2];    			//GTX号。其中预处理模块该字段为0
        BYTE  subMode[4];   		//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        BYTE  ModuleID[2];   		//模块ID号（CAN ID号）
#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  bak;					//备份：填0。
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  bak;					//备份：填0。
        #endif
#endif
        BYTE  ChipNum[2];
        BYTE  Fpga1VerNum[4];
        BYTE  Fpga2VerNum[4];
        BYTE  Fpga3VerNum[4];
        BYTE  Fpga4VerNum[4];
}SoftVersion_Num_Get_REQ;


//软件版本数信息应答 (0x038D)
typedef struct
{
        BYTE  Sequence[4];    		//流水号，默认0
        BYTE  GTX[2];    			//GTX号。其中预处理模块该字段为0
        BYTE  subMode[4];   		//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        BYTE  ModuleID[2];   		//模块ID号（CAN ID号）
#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  bak;					//备份：填0。
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  bak;					//备份：填0。
        #endif
#endif
        BYTE  Reasvered[2];
}SoftVersion_Num_Get_REP;


//软件版本热切换命令下发(0x030E—暂时不用实现)
typedef struct
{
        BYTE  Sequence[4];   		//流水号，默认0
        BYTE  GTX[2];    			//GTX号。其中预处理模块该字段为0
        BYTE  subMode[4];   		//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        BYTE  ModuleID[2];   		//模块ID号（CAN ID号）
#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  bak;					//备份：填0。
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  bak;					//备份：填0。
        #endif
#endif
        BYTE  ChipNum[2];
        BYTE  Fpga1Config[4];
        BYTE  Fpga2Config[4];
        BYTE  Fpga3Config[4];
        BYTE  Fpga4Config[4];
}Soft_ChangeV_REQ;


//软件版本热切换应答 (0x038E—暂时不用实现)
typedef struct
{
        BYTE  Sequence[4];    		//流水号，默认0
        BYTE  GTX[2];    			//GTX号。其中预处理模块该字段为0
        BYTE  subMode[4];   		//挂靠在预处理的子模块的数据包编码；目前该字段与协议格式中的数据包编码字段值保持一致即可。
        BYTE  ModuleID[2];   		//模块ID号（CAN ID号）
#ifdef BURN_VERSION
        #ifdef MSB_FLAG
        BYTE  bak;					//备份：填0。
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        #else
        BYTE  ChipLocation; 		//1 = 载板（基板），即该文件属于基板文件（该字段默认填1，除了综合综合处理模块可能会存在扣板，其他模块目前只有载板）；2 = 扣板（背板），即该文件属于扣板文件
        BYTE  bak;					//备份：填0。
        #endif
#endif
        BYTE  Reasvered[2];
}Soft_ChangeV_REP;



//参数控制表格式
typedef struct
{
        BYTE ChipLocation;
        DWORD WriteOffsetADDR;
        DWORD ReadStatusFlagOffsetADDR;
        DWORD ReadFlagClearADDR;
        DWORD ReadOffsetADDR;
}Progma_ADDR_Info;
typedef struct
{
        WORD  ModuleID;					//模块号
        DWORD WriteOffsetADDR;			//写地址
        DWORD ReadStatusFlagOffsetADDR;	//读状态
        DWORD ReadFlagClearADDR;		//读状态清除
        DWORD ReadOffsetADDR;			//读地址

}Progma_Para_Info;


//fpga flash控制管理
typedef struct
{
        BYTE  FLAG;  			//回复与否标示    0：等待回复  1：收到回复   2：回复超时
        BYTE  ChipLocation;
        BYTE  SendReqFlag;
        FPGA_INFO SoftVInfo;
}Flh_SoftV_Ctrl;

//flash 烧写管理
typedef struct
{
        BYTE  FLAG;  			//回复与否标示      0：等待回复  1：收到回复   2：回复超时 3:Flash固化数据接收失败 4:Flash固化数据文件序列号错误 5:Flash固化数据报文序列号错误
        BYTE  SlotID;			//槽位号
        BYTE  BurnMod;			//固化模式，0-烧写Flash,1-加载bit
#if 1
        BurnConfig m_BurnConfig;
#else
        BYTE  ChipLocation;
        BYTE  LoadModule;
        WORD  LoadFileSeq;
        WORD  DataPktSeq;		//发送包序号
        BYTE  VersionInfo[44];
#endif
        DWORD DataLen;	   		//固化文件总长度   补成1024整数倍
        DWORD SendLen;   		//当前固化长度
        WORD  pktsum;			//总包数
        WORD  CurSendLen;
        BYTE* pData;
}Flh_Burn_Ctrl;

//flash 读取管理
typedef struct
{
        BYTE  FLAG;  			///回复与否标示      0：等待回复  1：收到回复   2：回复超时 3:Flash固化数据接收失败 4:Flash固化数据文件序列号错误 5:Flash固化数据报文序列号错误 6:长度错误 7:校验错误 8：pData指针为空

        WORD  LoadFileSeq;   	//备份码
        BYTE  ChipLocation;   	//芯片位置
        BYTE  SendReqFlag;
        WORD  DataPktSeq;
        BYTE  VersionInfo[44];
//	DWORD  DataLen;	   		//read文件总长度
//  WORD     PktSum;
        BYTE  ReadStop;
        WORD  pktsum;
        DWORD  ReadLen;   		//当前read长度
        BYTE* pData;
}Flh_Read_Ctrl;

typedef struct
{
        WORD  ChipNum;
        BYTE FPGA1AllSoftInfo[180];
        BYTE FPGA2AllSoftInfo[180];
        BYTE FPGA3AllSoftInfo[180];
        BYTE FPGA4AllSoftInfo[180];
}Flh_AllInfo;

//软件信息获取
typedef struct
{
        BYTE  FLAG;  ///回复与否标示    0：等待回复  1：收到回复   2：回复超时
        BYTE  ChipLocation;
        BYTE  SendReqFlag;
        Flh_AllInfo m_Flh_AllInfo;
}Flh_GetInfo_Ctrl;

typedef struct
{
        WORD  ChipNum;
        WORD  FpgaCfg[4][2];
}flh_ConfInfo;

//运行配置下发
typedef struct
{
        BYTE  FLAG;  ///回复与否标示    0：等待回复  1：收到回复   2：回复超时
        BYTE  ChipLocation;
        BYTE SendReqFlag;
        flh_ConfInfo m_flh_ConfInfo;
}Flh_SetConfig_Ctrl;


//运行配置获取
typedef struct
{
        BYTE  FLAG;  ///回复与否标示    0：等待回复  1：收到回复   2：回复超时
        BYTE  ChipLocation;
        BYTE  SendReqFlag;
        flh_ConfInfo m_flh_ConfInfo;
}Flh_GetConfig_Ctrl;

//软件版本数下发
typedef struct
{
        BYTE  FLAG;  ///回复与否标示    0：等待回复  1：收到回复   2：回复超时
        BYTE  ChipLocation;
        BYTE  SendReqFlag;
        flh_ConfInfo m_flh_ConfInfo;
}Flh_SetSoftVNum_Ctrl;

//版本热切换
typedef struct
{
        BYTE  FLAG;  				///回复与否标示    0：等待回复  1：收到回复   2：回复超时
        BYTE  ChipLocation;			//载扣板标示，1--载板，2-扣板
        BYTE  SendReqFlag;
        flh_ConfInfo m_flh_ConfInfo;
}Flh_ChangeV_Ctrl;


////FLASH维护控制管理

typedef struct
{
        BYTE bFlhMngSta;  			////Flash维护状态
        BYTE bFlhProF;  			//Flash操作状态
        DWORD  wTimeOverCnt;  		//	//超时计数
        BYTE  bFlhOverF;
        Flh_SoftV_Ctrl sFlh_SoftV_Ctrl;
        Flh_Burn_Ctrl sFlh_Burn_Ctrl;
        Flh_Read_Ctrl sFlh_Read_Ctrl;
        Flh_GetInfo_Ctrl sFlh_GetInfo_Ctrl;
        Flh_SetConfig_Ctrl sFlh_SetConfig_Ctrl;
        Flh_GetConfig_Ctrl sFlh_GetConfig_Ctrl;
        Flh_SetSoftVNum_Ctrl sFlh_SetSoftVNum_Ctrl;
        Flh_ChangeV_Ctrl sFlh_ChangeV_Ctrl;
}FLASHMNG_CTRL;


#pragma pack()

/*
 * C++ support...
 */
#ifdef __cplusplus
         extern "C" {
#endif /* __cplusplus */

//初始化函数
BYTE ProgFlhGetCfgInit_JT(BYTE ChannelNum, BYTE* pCfg);

//数据打包函数
 void ProgSendReqData_JT(BYTE index,WORD code,BYTE* pData, WORD datalen);
 void SendProgSetReq_JT(WORD CANID, BYTE ChipLocation,BYTE index,WORD code,flh_ConfInfo* pConfig);

void ProgRead_JT(WORD DecID, DWORD StartAddr,WORD* pData,WORD len);
void ProgWrite_JT(BYTE index, WORD DecID, DWORD StartAddr,WORD* pData,WORD len);

//控制管理函数
void ProgFlhPro_JT();
void ProgDateRecv_JT(BYTE index);
void ProgDataRec_JT(BYTE index,WORD* pData, WORD len);
BYTE ProFlhGetSoftV_JT(BYTE index,Flh_SoftV_Ctrl* pFlh_SoftV_Ctrl, BYTE* ProgF);
BYTE ProFlhBurn_JT(BYTE index,Flh_Burn_Ctrl* pFlh_Burn_Ctrl, BYTE* ProgF);
BYTE ProFlhRead_JT(BYTE index,Flh_Read_Ctrl* pFlh_Read_Ctrl, BYTE* ProgF);
BYTE ProFlhGetInfo_JT(BYTE index,Flh_GetInfo_Ctrl* pFlh_GetInfo_Ctrl, BYTE* ProgF);
BYTE ProFlhSetConfig_JT(BYTE index,Flh_SetConfig_Ctrl* pFlh_SetConfig_Ctrl, BYTE* ProgF);
BYTE ProFlhGetConfig_JT(BYTE index,Flh_GetConfig_Ctrl* pFlh_GetConfig_Ctrl, BYTE* ProgF);
BYTE ProFlhSetSoftVNum_JT(BYTE index,Flh_SetSoftVNum_Ctrl* pFlh_SetSoftVNum_Ctrl, BYTE* ProgF);
BYTE ProFlhChangeV_JT(BYTE index,Flh_ChangeV_Ctrl* pFlh_ChangeV_Ctrl, BYTE* ProgF);
void ProFlhParaClear_JT(BYTE* OverTimeCnt);

//主控任务函数
void ProgFlhMng_JT(BYTE index);
void ProgFlhMngPro_JT(void);				//固化管理后台处理任务


///控制命令
//用户需要至少需要输入模块id和芯片位置
BYTE ProFlhStartGetSoftV_JT(WORD CANID, BYTE ChipLocation);
BYTE ProFlhStartBurn_JT(WORD CANID, BYTE ChipLocation, BYTE* pConfig, DWORD DataLen, BYTE* pData);
BYTE ProFlhStartRead_JT(WORD CANID, BYTE ChipLocation,WORD FileCode,BYTE* pData);
BYTE ProFlhStartGetAllInfo_JT(WORD CANID, BYTE ChipLocation);
BYTE ProFlhStartSetConfig_JT(WORD CANID, BYTE ChipLocation, BYTE* pConfig);
BYTE ProFlhStartGetConfig_JT(WORD CANID, BYTE ChipLocation);
BYTE ProFlhStartSetSoftVNum_JT(WORD CANID, BYTE ChipLocation, BYTE* pConfig);
BYTE ProFlhStartChangeVNum_JT(WORD CANID, BYTE ChipLocation, BYTE* pConfig);

//状态获取
 BYTE ProgFlhMngStaGet_JT(WORD CANID);
 BYTE* ProgFlhSoftVGet_JT(WORD CANID);
 BYTE* ProgFlhAllInfoGet_JT(WORD CANID);
 BYTE* ProgFlhConfigGet_JT(WORD CANID);
 BYTE* ProgFlhReadResGet_JT(WORD CANID,DWORD* FileLen);
 BYTE ProgFlhProFGet_JT(WORD CANID);

 BYTE respFlhStatus_JT(BYTE index, WORD flag);
 /*
  * C++ support...
  */
#ifdef __cplusplus
          }
#endif /* __cplusplus */


 //test fun
// void testBurn();
#endif
