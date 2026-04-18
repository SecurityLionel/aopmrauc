/*******************************************************************************
*文件名：Emif.c
*作    用： 用于声明Emif相关的接口函数。
*版    本：Version 1.0  创建于2020.12.05
*******************************************************************************/
#include "Emif.h"

/*******************************************************************************
*函数名：EmifInit()
*功    能： EMIF初始化
*参    数： 无
*******************************************************************************/
void EmifInit()
{
	unsigned int AxCR_RegV=0,Awccr_RegV=0;
	EMIF_AWCCR_Config* pAwccr=(EMIF_AWCCR_Config*)&Awccr_RegV;
	EMIF_AxCR_Config* pregV=(EMIF_AxCR_Config*)&AxCR_RegV;

	RCSR=RCSR | 0x40000000;//EMIF功能扩展，包括32位

	//异步等待周期配置
	pAwccr->MAX_EXT_WAIT = 0x80;
	pAwccr->CE0_TYPE = 0;	//异步总线
	pAwccr->CE1_TYPE = 0;
	pAwccr->CE2_TYPE = 0;
	pAwccr->CE3_TYPE = 0;
	pAwccr->CS2_WAIT = 0;
	pAwccr->CS3_WAIT = 0;
	pAwccr->CS4_WAIT = 0;
	pAwccr->CS5_WAIT = 0;
	pAwccr->WP0 = 1;
	pAwccr->WP1 = 1;
	pAwccr->bak2 = 3;

	AWCCR=Awccr_RegV; 		//0xf0000080;      //CE0配置为异步存储器，CE1配置为异步存储器，CE2配置为异步存储器。CE3配置为异步存储器。

	//总线中断保持时间设置
	pregV->ASIZE = 1; 		//16bit模式
	pregV->R_HOLD = 7; 		//读保持时间
	pregV->R_STROBE = 31;	//读触发时间
	pregV->R_SETUP = 15; 	//读建立时间
	pregV->W_HOLD = 7; 		//写保持时间
	pregV->W_STROBE = 31;	//写触发时间
	pregV->W_SETUP = 15; 	//写建立时间
	pregV->EW = 0; 			//扩展等待模式
	pregV->SS = 0; 			//选择触发模式
	pregV->TA = 3;

	A1CR=AxCR_RegV;		//0x04222112;       //CE0配置为16位模式
//	pregV->ASIZE = 2;
	A2CR=AxCR_RegV;		//0x04222112;       //CE1配置为32位模式
	A3CR=AxCR_RegV;		//0x04222112;       //CE2配置为32位模式
	A4CR=AxCR_RegV;		//0x04222112;       //CE3配置为32位模式
}

