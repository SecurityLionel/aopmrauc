/*******************************************************************************
*文件名：Emif.h
*作    用： 用于声明Emif相关的接口函数。
*版    本：Version 1.0  创建于2020.12.05
*******************************************************************************/
#ifndef  _EMIF_H
#define  _EMIF_H

/************************EMIF 寄存器**********************************************************/
#define RCSR	     *(unsigned int*)0x20C00000   //版本代码和状态寄存器
#define AWCCR	     *(unsigned int*)0x20C00004   //异步等待周期配置寄存器
#define A1CR	     *(unsigned int*)0x20C00010   //CE0空间配置寄存器
#define A2CR	     *(unsigned int*)0x20C00014   //CE1空间配置寄存器
#define A3CR	     *(unsigned int*)0x20C00018   //CE2空间配置寄存器
#define A4CR	     *(unsigned int*)0x20C0001C   //CE3空间配置寄存器

//AWCCR寄存器配置信息
typedef struct{
	unsigned int MAX_EXT_WAIT:8;		//最大等待周期数，在扩展异步周期终止前，EMIF32将等待（MAX_EXT_WAIT+1）*16个周期
	unsigned int CE0_TYPE:2;			//CE0存储器类型,0-异步存储器，1-同步存储器
	unsigned int CE1_TYPE:2;			//CE1存储器类型,0-异步存储器，1-同步存储器
	unsigned int CE2_TYPE:2;			//CE1存储器类型,0-异步存储器，1-同步存储器
	unsigned int CE3_TYPE:2;			//CE1存储器类型,0-异步存储器，1-同步存储器

	unsigned int CS2_WAIT:2;			//CE0的WAIT映射位，0-使用WAIT【0】,1-使用WAIT【1】
	unsigned int CS3_WAIT:2;			//CE1的WAIT映射位，0-使用WAIT【0】,1-使用WAIT【1】
	unsigned int CS4_WAIT:2;			//CE2的WAIT映射位，0-使用WAIT【0】,1-使用WAIT【1】
	unsigned int CS5_WAIT:2;			//CE3的WAIT映射位，0-使用WAIT【0】,1-使用WAIT【1】

	unsigned int bak1:4;
	unsigned int WP0:1;					//定义WAIT[0]的有效极性，0-低有效，1-高有效
	unsigned int WP1:1;					//定义WAIT[1]的有效极性，0-低有效，1-高有效
	unsigned int bak2:2;				//恒为1
}EMIF_AWCCR_Config;

//AxCR寄存器配置信息
typedef struct{
	unsigned int ASIZE:2;		//异步存储器大小，0-8，1-16,2-32,3-保留
	unsigned int TA:2;			//Turn Around周期数
	unsigned int R_HOLD:3;		//读操作保持周期数
	unsigned int R_STROBE:6;	//读操作触发时间周期数
	unsigned int R_SETUP:4;		//读建立时间周期数
	unsigned int W_HOLD:3;		//写操作保持周期数
	unsigned int W_STROBE:6;	//写操作触发时间周期数
	unsigned int W_SETUP:4;		//写建立时间周期数
	unsigned int EW:1;			//扩展等待模式，0-无效，1-有效
	unsigned int SS:1;			//选择触发模式，0-无效，1-有效
}EMIF_AxCR_Config;

extern void EmifInit();

#endif
