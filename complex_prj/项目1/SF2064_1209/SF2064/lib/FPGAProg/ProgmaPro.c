/*
 * 实现flash固化、读取、配置等一系列操作
 * flash若只有128M 只能有黄金版本，只能固化版本0，不可读取
 * falsh若有256M，可以固化读取版本1
 * 因为与fpga通过emif（16位总线）传输数据因此使用了16位大端序
 * 数据外层校验使用CRCR16-8005，固化文件内层校验不清楚使用的何种校验方式，让fpga不判内层校验
 * fpga回复均没有填写校验字段，因此屏蔽了回复的校验比对
 * 目前设置最多16个模块，每个模块最多4个芯片，若超过这个限制需要修改部分宏定义和Flh_XXX_Ctrl结构体中芯片信息的长度
 * 
 */


/*

          ---------CPU---------<----交互接口1----->FPGA1-----------<---------->FLASH
                                                     |
                                                     交
                                                     互
                                                     接
                                                     口
                                                     2
                                                     |
                                                     |
                                                   FPGA2------------<------>FLASH
                                                     .
                                                     .
                                                     .
*/

/*

FPGA首次固化流程如下：
Step1：cpu端下发运行配置指令设置芯片有效版本信息及芯片数目,配置下发后收到FPGA回复表示设置成功；
Step2: cpu端发送软件版本数下发指令设置芯片数目和每个芯片的版本数目，配置下发后收到FPGA回复表示设置成；
Step3：发送执行文件加载下发指令发送给FPGA，一个命令包固化一页（1024Byte）数据，收到FPGA回复后再固化下一页数据，直至所有数据固化完毕。
Step4：固化完毕后可以通过备份控制命令下发读取固化文件，回读固化情况。可以发送版本热切换命令进行版本切换，也可以重新上电的方式确认是否可以加载。
运行配置指令和软件版本数下发在首次固化时需要配置给FPGA此后只发送执行文件加载下发指令进行文件固化即可。

*/

/*
不同型号的flash可以存储的版本数目并不相同，128M的flash只可以固化一个版本0,256M的flash可以固化多个版本。备份控制命令只能读取版本1及以上的固化文件，无法读取版本0的文件。

*/
#include<stdio.h>
#include"ProgmaPro.h"
#include"CRC16.h"

extern int Vx7_0_RioReadDataL(unsigned short channel, unsigned short logicId, const int offset, char * pBuf, const int size);
extern int Vx7_0_RioWriteDataL(unsigned short channel, unsigned short logicId, const int offset, const char * pData, const int size);

#ifdef DSP_M6678
#pragma DATA_SECTION(sFLASHMNG_CTRL, ".ddr_user");
#pragma DATA_ALIGN(sFLASHMNG_CTRL, 8);
#endif
static FLASHMNG_CTRL sFLASHMNG_CTRL[MODULE_NUM];

#ifdef DSP_M6678
#pragma DATA_SECTION(g_ProgRecvData, ".ddr_user");
#pragma DATA_ALIGN(g_ProgRecvData, 8);
#endif
static WORD g_ProgRecvData[MODULE_NUM][600];

#ifdef DSP_M6678
#pragma DATA_SECTION(g_ProgSendData, ".ddr_user");
#pragma DATA_ALIGN(g_ProgSendData, 8);
#endif
static WORD g_ProgSendData[MODULE_NUM][PKT_DATA_LEN/2 + 80];
static DWORD g_ProgSendDatabuf[MODULE_NUM][PKT_DATA_LEN+100];


//一组默认地址，不过配置后会被覆盖
static Progma_Para_Info Progma_Para_Info_Table[MODULE_NUM] = {
//  模块号          写地址            读状态地址       读状态清除地址         读地址
    {1, 		0x00110000, 	0x00118000, 0x00118000, 0x00110000},	//
	{2, 		0x00110000, 	0x00118000, 0x00118000, 0x00110000},	//
	{3, 		0x00110000, 	0x00118000, 0x00118000, 0x00110000},	//
	{4, 		0x00110000, 	0x00118000, 0x00118000, 0x00110000},	//
	{5, 		0x00110000, 	0x00118000, 0x00118000, 0x00110000},	//
	{6, 		0x00110000, 	0x00118000, 0x00118000, 0x00110000},	//
	{7, 		0x00110000, 	0x00118000, 0x00118000, 0x00110000},	//
	{8, 		0x00110000, 	0x00118000, 0x00118000, 0x00110000},	//
	{9, 		0x00110000, 	0x00118000, 0x00118000,	0x00110000}, 	//
	{10,		0x00110000, 	0x00118000, 0x00118000,	0x00110000}, 	//
	{11,		0x00110000, 	0x00118000, 0x00118000,	0x00110000}, 	//
	{12,		0x00110000, 	0x00118000, 0x00118000,	0x00110000}, 	//
	{13,		0x00110000, 	0x00118000, 0x00118000,	0x00110000}, 	//
	{14,		0x00110000, 	0x00118000, 0x00118000,	0x00110000}, 	//
	{15,		0x00110000, 	0x00118000, 0x00118000,	0x00110000}, 	//
	{16,		0x00110000, 	0x00118000, 0x00118000,	0x00110000}, 	//

};

//需要注意：不定义为小端 放开define则为大端
//大小端标识，未定义为小端，定义则为大端
  

#ifdef MSB_FLAG
#define Prog_BYTE2WORD(b1,b2)\
	((WORD)((BYTE)(b1)) | ((WORD)((BYTE)(b2)<<8)))
#define Prog_BYTE2DWORD(b1,b2,b3,b4)\
	((DWORD)((BYTE)(b1)) | ((DWORD)((BYTE)(b2)<<8)) | ((DWORD)((BYTE)(b3)<<16)) | ((DWORD)((BYTE)(b4)<<24)))
#else
#define Prog_BYTE2WORD(b1,b2)\
	((WORD)((BYTE)(b2)) | ((WORD)((BYTE)(b1)<<8)))
#define Prog_BYTE2DWORD(b1,b2,b3,b4)\
	((DWORD)((BYTE)(b4)) | ((DWORD)((BYTE)(b3)<<8)) | ((DWORD)((BYTE)(b2)<<16)) | ((DWORD)((BYTE)(b1)<<24)))	
#endif

void WORD2MSB(WORD* data,WORD len)    //字长度
{
        WORD i;
        BYTE a,b;
        if(len==0)
        {
                return;
        }
        for(i=0;i<len;i++)
        {
                a = *data>>8;
                b = *data&0xff;
                *data = ((WORD)b<<8)|a;
                data++;
        }

}

#define PROG_DEBUG

/*
@FindParaIndex
根据CanID获取参数配置表的下标。CanID只有8bit，高4bit是通道号对应底板上的槽位, 低4bit是模块内部FPGA的id号(9对应k7/Z7, A~D对应v7)
返回值：0XFF---未找到
   0-23  有效值
   其他--无效值
*/
BYTE FindParaIndex(WORD CanID)
{
	int res = 0XFF;
	int i;
	for(i=0;i<MODULE_NUM;i++)
        {
		if(Progma_Para_Info_Table[i].ModuleID == CanID)
		{
			res = i;
			return res;
		}
	}

	return res;
}

int decId2DstId(WORD DecID)
{
    if(DecID > 7 ){
        printf("ERR:    transformate DecID to DstId failed\n");
        return -1;
    }

    // 采集板目的ID
    if(DecID == 5 || DecID == 6){
        return 9;
    }

    // 解调板目的ID
    if(DecID < 5 || DecID == 7){
        return 0xC;
    }
}

/*
emif总线 fpga地址与dsp地址呈现2倍关系
16位总线
*/
#if 0
void SingleEmifRead(DWORD ADDR, WORD* pData)
{
	*pData = (*(WORD*)ADDR);
}

void SingleEmifWrite(DWORD ADDR, WORD value)
{
	(*(WORD*)ADDR) = value;
}
#endif
/***************数据读取*******************
*DecID		-- 槽位号(0~6)
*StartAddr	-- 源地址（FPGA起始地址）
*pData 		-- 目的地址
*len		-- 长度（WORD长度）
*******************************************/
void ProgRead(WORD DecID, DWORD StartAddr,WORD* pData,WORD len)
{
        WORD i,databuf, channel, dstId;
        channel = DecID - 1;

//        DecID <<= 4;

        for(i=0;i<len;i++)
        {
#ifdef DSP_M6678			//EMIF交互
                *pData = *(WORD*)(StartAddr+EMIFBASEADDR);
                StartAddr += 2;
#else       //SRIO交互
            dstId = decId2DstId(DecID);

            //SRIO交互   srio按字节传输PPC若为大端模式word数据0x1234   若为小端模式0x3412需进行大小端转换
//            Vx7_0_RioReadDataL(channel, 0x9, (const int)(StartAddr),(char *)&databuf,sizeof(databuf));
            Vx7_0_RioReadDataL(channel, dstId, (const int)(StartAddr),(char *)&databuf,sizeof(databuf));
#endif
            *pData = databuf;
            StartAddr += 8;

            pData++;
        }
}

#if 1
//按包写入FPGA
/*************数据写入*******************
*DecID		-- 槽位号(0~6)
*StartAddr	-- 目的地址（FPGA起始地址）
*pData 		-- 源地址
*len		-- 长度（WORD长度）
****************************************/
void ProgWrite(BYTE index, WORD DecID, DWORD StartAddr,WORD* pData,WORD len)
{
	WORD *Pbuf;
    WORD i, channel, dstId;

        channel = DecID - 1;
#ifdef DSP_M6678
	for(i=0;i<len;i++)		//EMIF交互
	{				
		*(WORD*)(StartAddr+EMIFBASEADDR) = *pData;
		StartAddr += 2;		
		pData++;
	}
#else
//        DecID <<= 4;

	Pbuf = g_ProgSendDatabuf[index];
	if(Pbuf==NULL)
	{	return;}


	for(i=0;i<len;i++)
	{
//        *pData = ((*pData & 0xff) << 8)|((*pData & 0xff00) >> 8);
		Pbuf[i*4] = *pData;
        Pbuf[i*4 + 1] = *pData;
        Pbuf[i*4 + 2] = *pData;
        Pbuf[i*4 + 3] = *pData;

		pData++;
	}

    dstId = decId2DstId(DecID);

//    Vx7_0_RioWriteDataL(channel, 0x9, (const int)(StartAddr), (const char *)(Pbuf), len*8);
    Vx7_0_RioWriteDataL(channel, dstId, (const int)(StartAddr), (const char *)(Pbuf), len*8);
#endif
}
#else
//按字写入FPGA
/*************数据写入*******************
*DecID		-- 槽位号
*StartAddr	-- 目的地址（FPGA起始地址）
*pData 		-- 源地址
*len		-- 长度（WORD长度）
****************************************/

void ProgWrite(BYTE index,WORD DecID,DWORD StartAddr,WORD* pData,WORD len)
{
	WORD i,databuf;

	DecID <<= 4;
	for(i=0;i<len;i++)
	{
#ifdef DSP_M6678			//EMIF交互		
		*(WORD*)(StartAddr+EMIFBASEADDR) = *pData;
		StartAddr += 2;
#else 						//SRIO交互
		databuf = *pData;
		Vx7_0_RioWriteDataL(DecID,(const int)(StartAddr),(const char *)(&databuf),sizeof(databuf));	
//		StartAddr += 8;
#endif
		pData++;		
	}
}
#endif
//初始化
void ProgFlhConfigInit()
{
	BYTE i;
	for(i=0;i<MODULE_NUM;i++)
	{
		memset(&sFLASHMNG_CTRL[i], 0, sizeof(sFLASHMNG_CTRL[i]));
	}
	
}

/*
    输入 数目和配置表，修改初始参数表
    返回值：0--成功     	1--失败
*/
BYTE ProgFlhGetCfgInit(BYTE ChannelNum, BYTE* pCfg)
{

        if(ChannelNum>MODULE_NUM||pCfg==NULL)
        {
                printf("ProgFlhGetCfgInit:err para\r\n");
                return 1;
        }

        memcpy(&Progma_Para_Info_Table,pCfg,ChannelNum*sizeof(Progma_Para_Info));
        ProgFlhConfigInit();
        return 0;

}

/*
@ProFlhParaClear
清空固化超时参数
*/
void ProFlhParaClear(BYTE* OverTimeCnt)
{
        *OverTimeCnt = 0;
}

/*
@ProFlhClear
清空固化超时计数标志
*/

void ProFlhClear(BYTE index)
{
    if(index<MODULE_NUM)
        {
                sFLASHMNG_CTRL[index].bFlhOverF = 0;
        }

}

/*
@ProFlhStart
固化开始    超时计数清空，超时计数标志为1
*/
void ProFlhStart(BYTE index)
{
         if(index<MODULE_NUM)
        {
                sFLASHMNG_CTRL[index].bFlhOverF = 1;
                sFLASHMNG_CTRL[index].wTimeOverCnt = 0;
        }

        //sFLASHMNG_CTRL[index].bFlhProF = FLH_WORKING;
}

void ProgFlhPro()
{
	BYTE i;
	for(i=0;i<MODULE_NUM;i++)
	{
		if(sFLASHMNG_CTRL[i].bFlhMngSta!=FLH_IDLESTA)
		{
			ProgFlhMng(i);
		}
	}
}
/************固化数据发送********************
*index   --通道号 
*code    --报文编码
*pData   --数据内容
*datalen --数据长度
******************************************/
void ProgSendBurnData(BYTE index,WORD code,BYTE* pData, WORD datalen)
{
	WORD i,len = sizeof(FLASH_MSG)+datalen;
	WORD wordlen = len/2;
	
        if(index>=MODULE_NUM||pData==NULL||wordlen>PKT_DATA_LEN/2 + 80)
        {
                return;
        }

	FLASH_MSG *temp = (FLASH_MSG *)g_ProgSendData[index];
	temp->StartSign = 0X7E7E;
	temp->dataLen = len;
	temp->sourceaddr = 0;
	temp->targetaddr = 0;
	temp->pkgNum = sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.pktsum;
	temp->pkgIndex = sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.m_BurnConfig.LoadDataSeq;
	temp->code = code;

	g_ProgSendData[index][wordlen-2]= GetCrc16(0,(BYTE*)temp,len-4,1);
	g_ProgSendData[index][wordlen-1] = 0x0A0D;

        //若是PPC需根据PPC大小端与否进行字节转换
        ProgWrite(index, Progma_Para_Info_Table[index].ModuleID,Progma_Para_Info_Table[index].WriteOffsetADDR,(WORD*)temp,wordlen);
#ifdef DSP_M6678
	for(i=0;i<len*10;i++)
		;
#endif	
	ProFlhStart(index);	
}


/************数据发送********************
*index   --通道号 
*code    --报文编码
*pData   --数据内容
*datalen --数据长度
******************************************/
void ProgSendReqData(BYTE index,WORD code,BYTE* pData, WORD datalen)
{
	WORD i,len = sizeof(FLASH_MSG)+datalen;
	WORD wordlen = len/2;
	memset(g_ProgSendData[index],0,len);
        if(index>=MODULE_NUM||pData==NULL||wordlen>PKT_DATA_LEN/2 + 80)
        {
                return;
        }
	FLASH_MSG *temp = (FLASH_MSG *)g_ProgSendData[index];
	temp->StartSign = 0X7E7E;
	temp->dataLen = len;
	temp->code = code;
	memcpy(temp->data,pData,datalen);
	if(code==FLH_BURNDATA)
	{
		temp->pkgNum = sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.pktsum;
		temp->pkgIndex = sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.m_BurnConfig.LoadDataSeq;
	}
	else
	{
		temp->pkgNum = 1;
		temp->pkgIndex =1;
	}
	g_ProgSendData[index][wordlen-2]= GetCrc16(0,(BYTE*)temp,len-4,1);
	g_ProgSendData[index][wordlen-1] = 0x0A0D;

        ProgWrite(index, Progma_Para_Info_Table[index].ModuleID,Progma_Para_Info_Table[index].WriteOffsetADDR,(WORD*)temp,wordlen);
#ifdef DSP_M6678	
	for(i=0;i<len*10;i++)
		;
#endif	
	ProFlhStart(index);	
}

/*****************配置数据打包发送********************
*CANID        -- 槽位号      物理槽位号
*ChipLocation -- 载扣板标示，1--载板，2-扣板
*index		  -- 通道号  
*code         -- 报文编码
*pConfig      -- 配置信息
****************************************************/
void SendProgSetReq(WORD CANID, BYTE ChipLocation,BYTE index,WORD code,flh_ConfInfo* pConfig)
{
    WORD len = sizeof(SoftConfig_Set_REQ)+4*pConfig->ChipNum;
    WORD wordlen = len/2;
    memset(g_ProgSendData[index],0,len);
    SoftConfig_Set_REQ * temp;
    if(index>=MODULE_NUM||pConfig==NULL||wordlen>PKT_DATA_LEN/2 + 80)
    {
            return;
    }
    temp= (SoftConfig_Set_REQ*)g_ProgSendData[index];
    temp->StartSign = 0X7E7E;
    temp->dataLen = len;
    temp->pkgNum = 1;
    temp->pkgIndex = 1;
    temp->code = code;
    temp->subMode[1] = code;
    temp->ModuleID =CANID;
#ifdef BURN_VERSION
    temp->ChipLocation = ChipLocation;
#endif
    memcpy(&temp->ChipNum, &pConfig->ChipNum,4*pConfig->ChipNum+2);
    g_ProgSendData[index][wordlen-2]= GetCrc16(0,(BYTE*)temp,len-4,1);
    g_ProgSendData[index][wordlen-1]= 0x0A0D;

    ProgWrite(index, Progma_Para_Info_Table[index].ModuleID,Progma_Para_Info_Table[index].WriteOffsetADDR,(WORD*)temp,wordlen);
    ProFlhStart(index);
}



/*
@ProgDateRecv
轮询ack标志位，若为1，读出回复报文，并解析
*/
void ProgDateRecv(BYTE index)
{

//获取到emif标志位为1
	WORD flag = 0,tempdatalen,checksum;
	WORD *pdata=0;
	if(index>=MODULE_NUM)
	{
		return;
	}

	/*读取cpu与fpga交互接口是否有交互数据*/
	ProgRead(Progma_Para_Info_Table[index].ModuleID,Progma_Para_Info_Table[index].ReadStatusFlagOffsetADDR,&flag,1);

	if(flag)
    {
		ProgWrite(index, Progma_Para_Info_Table[index].ModuleID,Progma_Para_Info_Table[index].ReadFlagClearADDR,&flag,1);

		if(sFLASHMNG_CTRL[index].bFlhMngSta==FLH_IDLESTA)
                {
                        printf("ProgDateRecv:FLH_IDLESTA recv ACK!\r\n");
                        return;
		}
		pdata = (WORD *)g_ProgRecvData[index];
		ProgRead(Progma_Para_Info_Table[index].ModuleID,Progma_Para_Info_Table[index].ReadOffsetADDR,pdata,2);

		if(pdata[0]!=0x7e7e)
		{
			#ifdef PROG_DEBUG	
                        printf("ProgDateRecv:pkt head err!\r\n");
                        #endif
                        return;
		}
		if(pdata[1]>MAX_REP_LEN||(pdata[1]%2!=0))
		{
			#ifdef PROG_DEBUG	
                        printf("ProgDateRecv:pkt len err!\r\n");
                        #endif
                        return;
		}
		tempdatalen = pdata[1]/2;		
        ProgRead(Progma_Para_Info_Table[index].ModuleID,Progma_Para_Info_Table[index].ReadOffsetADDR + HEAD_ADDR_OFFSET * 8,pdata+2,tempdatalen-2);
		if(pdata[tempdatalen-1]!=0x0a0d)
		{
			#ifdef PROG_DEBUG	
                        printf("ProgDateRecv:pkt end err!\r\n");
                        #endif
                        return;
		}

		/*checksum = GetCrc16(0,(BYTE*)g_ProgRecvData[index],tempdatalen-4,1);
		if(g_ProgRecvData[index][tempdatalen-2]!=checksum)
		{
			#ifdef PROG_DEBUG	
			printf("ProgDateRecv:外层校验失败!\r\n");
			#endif			
			return;
		}*/

            ProgDataRec(index,pdata,tempdatalen);
	}
}

/*

   查询当前快烧状态所等待的回复包类型
*/

WORD GetRepType(WORD status)
{
        WORD reptype = 0xff;
        switch(status)
        {
                case FLH_GETSOFTVSTA:
                {
                        reptype = FLH_Get_SOFTV_REP;
                        break;
                }
                case FLH_BURNSTA:
                {
                        reptype = FLH_BURNDATA_REP;
                        break;
                }
                case FLH_READSTA:
                {
                        reptype = FLH_READ_REP;
                        break;
                }
                case FLH_GETINFOSTA:
                {
                        reptype = FLH_GET_SOFTINFO_REP;
                        break;
                }
                case FLH_SETCFGSTA:
                {
                        reptype = FLH_SET_CONFIG_REP;
                        break;
                }
                case FLH_GETCFGSTA:
                {
                        reptype = FLH_GET_CONFIG_REP;
                        break;
                }
                case FLH_SETVNUMSTA:
                {
                        reptype = FLH_SET_VERNUM_REP;
                        break;
                }
                case FLH_CHGEVSTA:
                {
                        reptype = FLH_CHANGE_VERSION_REP;
                        break;
                }
        }
        return reptype;
}

/*
	@ProgDataRec
	解析回复报文，并更新相关参数
*/
#if 1
void ProgDataRec(BYTE index,WORD* pData, WORD len)
{
        WORD temp, getreptype;
        DWORD t_datalen,datdcnt;
        FLASH_MSG* pFLASH_MSG = (FLASH_MSG*)pData;
        if(index>MODULE_NUM||pData==NULL||len>MAX_REP_LEN||len<10)
        {
                return;
        }
        ProFlhClear(index);
        //状态与回复包不匹配
        getreptype = GetRepType(sFLASHMNG_CTRL[index].bFlhMngSta);
        if(pFLASH_MSG->code!=getreptype)
        {
                return;
        }
        switch(pFLASH_MSG->code)
        {
                case FLH_Get_SOFTV_REP:
                {

                        SOFT_VERSION_REP* pSOFT_VERSION_REP = (SOFT_VERSION_REP*)pFLASH_MSG->data;
                        sFLASHMNG_CTRL[index].sFlh_SoftV_Ctrl.FLAG = 1;
                        temp = pSOFT_VERSION_REP->ChipNum;
                        if(temp>MAX_CHIP_NUM)
                        {
                                #ifdef PROG_DEBUG
                                printf("ProgDataRec:ChipNum>4!\r\n");
                                #endif
                                temp = 4;
                        }
                        if(temp==0)
                        {
                                #ifdef PROG_DEBUG
                                printf("ProgDataRec:ChipNum==0!\r\n");
                                #endif
                        }
                        sFLASHMNG_CTRL[index].sFlh_SoftV_Ctrl.SoftVInfo.ChipNum = temp;
                        memcpy(sFLASHMNG_CTRL[index].sFlh_SoftV_Ctrl.SoftVInfo.FpgaBlockInfo,pSOFT_VERSION_REP->FpgaBlockInfo,temp*2);
                        break;
                }
                case FLH_BURNDATA_REP:
                {
                        BinFile_Send_REP* pBinFile_Send_REP = (BinFile_Send_REP*)pFLASH_MSG->data;
                        if(sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.m_BurnConfig.LoadFileSeq!=pBinFile_Send_REP->LoadFileSeq)
                        {
                                sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.FLAG = 4;
                                printf("ProgDataRec:FLH_BURNDATA_REP fileseq err!(%d %d)\r\n",sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.m_BurnConfig.LoadFileSeq, pBinFile_Send_REP->LoadFileSeq);
                                return;
                        }
                        if(sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.m_BurnConfig.LoadDataSeq!=pBinFile_Send_REP->LoadDataSeq)
                        {
                                sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.FLAG = 5;
                                printf("ProgDataRec:FLH_BURNDATA_REP DataPktSeq err[0x%x|0x%x]!\r\n",sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.m_BurnConfig.LoadDataSeq,pBinFile_Send_REP->LoadDataSeq);
                                return;
                        }
                        if(pBinFile_Send_REP->LoadDataRecvStatus!=1)
                        {
                                sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.FLAG = 3;
                                printf("ProgDataRec:FLH_BURNDATA_REP recv data err!\r\n");
                                return;
                        }
                        sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.FLAG = 1;
                        sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.SendLen += sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.CurSendLen;
                        if(sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.m_BurnConfig.LoadDataSeq == sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.pktsum)
                        {
                                printf("ProgDataRec:burn blk done,DataPktSeq=%d!\r\n",sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.m_BurnConfig.LoadDataSeq);
                        }
                        break;
                }
                case FLH_READ_REP:
                {
                        BinFile_Read_REP* pBinFile_Read_REP = (BinFile_Read_REP*)pFLASH_MSG->data;
                        if(sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.pData==NULL)
                        {
                                sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.FLAG= 8;
                                #ifdef PROG_DEBUG
                                printf("ProgDataRec:FLH_READ_REP pdata== nullptr!\r\n");
                                #endif
                                return;
                        }
                        //t_datalen = Prog_BYTE2DWORD(pBinFile_Read_REP->DataLen[0],pBinFile_Read_REP->Data[1],pBinFile_Read_REP->Data[2],pBinFile_Read_REP->Data[3]);
                        t_datalen = ((DWORD)pBinFile_Read_REP->DataLen[0]<<16)|pBinFile_Read_REP->DataLen[1];
                        /*if(t_datalen>32*1024)
                        {
                                sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.FLAG= 6;
                                #ifdef PROG_DEBUG
                                printf("ProgDataRec:读取flash回复文件长度过大!\r\n");
                                #endif
                                return;
                        }*/
                        if(t_datalen!=PKT_DATA_LEN)
                        {
                                sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.FLAG= 6;
                                #ifdef PROG_DEBUG
                                printf("ProgDataRec:flash  rep data len !=1024!\r\n");
                                #endif
                                return;
                        }
                        if(sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.LoadFileSeq!=pBinFile_Read_REP->FileSeq)
                        {
                                sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.FLAG = 4;
                                printf("ProgDataRec:FLH_READ_REP LoadFileSeq err!\r\n");
                                return;
                        }
                        if(sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.DataPktSeq!=pBinFile_Read_REP->PktSeq)
                        {
                                sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.FLAG = 5;
                                printf("ProgDataRec:FLH_READ_REP DataPktSeq err!\r\n");
                                return;
                        }
                /*	temp = GetCrc16(0,pBinFile_Read_REP->Data,t_datalen,1);
                        if(temp!=pBinFile_Read_REP->DataCRC)
                        {
                                sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.FLAG = 7;
                                printf("ProgDataRec:烧写回复接收失败!\r\n");
                                return;
                        }*/

                        datdcnt = pBinFile_Read_REP->PktSeq-1;
                        datdcnt = datdcnt*PKT_DATA_LEN;
                        if(datdcnt+PKT_DATA_LEN>MAX_FILE_LEN)
                        {
                                printf("ProgDataRec:FLH_READ_REP read file len over 14MB!\r\n");
                                sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.FLAG = 9;
                                                                return;
                        }
                        if(0 == sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.pktsum)
                        {
                                sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.pktsum = pFLASH_MSG->pkgNum;
                        }
                        if(pBinFile_Read_REP->PktSeq>=pFLASH_MSG->pkgNum||pBinFile_Read_REP->PktSeq>=MAX_REP_PKTNUM)
                        {
                        //收到正确尾包后不用给fpga回复，避免fpga再接着读下一包
                                sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.ReadStop = 0x55;
                                printf("ProgDataRec:read file done\r\n");
                        }
                        sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.FLAG = 1;
                        if(sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.DataPktSeq%128==0)
                        {
//				#ifdef PROG_DEBUG
                                printf("ProgDataRec:read one blk done, AllSeq:%d|DataPktSeq:%d!\r\n",sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.pktsum,sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.DataPktSeq);
//				#endif
                        }
                        memcpy(sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.VersionInfo,pBinFile_Read_REP->VersionInfo,44);
                        memcpy(&sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.pData[datdcnt],pBinFile_Read_REP->Data,t_datalen);
                        break;
                }
                case FLH_GET_SOFTINFO_REP:
                {
                        SoftAllInfo_REP* pSoftAllInfo_REP = (SoftAllInfo_REP*)pFLASH_MSG->data;
                        sFLASHMNG_CTRL[index].sFlh_GetInfo_Ctrl.FLAG = 1;
                        temp = pSoftAllInfo_REP->ChipNum;
                        if(temp>MAX_CHIP_NUM)
                        {
                                #ifdef PROG_DEBUG
                                printf("ProgDataRec:FLH_GET_SOFTINFO_REP ChipNum>4!\r\n");
                                #endif
                                temp = 4;
                        }
                        if(temp==0)
                        {
                                #ifdef PROG_DEBUG
                                printf("ProgDataRec:FLH_GET_SOFTINFO_REP ChipNum==0!\r\n");
                                #endif
                        }
                        sFLASHMNG_CTRL[index].sFlh_GetInfo_Ctrl.m_Flh_AllInfo.ChipNum = temp;
                        memcpy(sFLASHMNG_CTRL[index].sFlh_GetInfo_Ctrl.m_Flh_AllInfo.FPGA1AllSoftInfo,pSoftAllInfo_REP->FpgaVer,temp*180);
                        break;

                }
                case FLH_SET_CONFIG_REP:
                {
                        sFLASHMNG_CTRL[index].sFlh_SetConfig_Ctrl.FLAG = 1;
                        break;
                }
                case FLH_GET_CONFIG_REP:
                {
                        SoftConfig_Get_REP* pSoftConfig_Get_REP = (SoftConfig_Get_REP*)pFLASH_MSG->data;
                        sFLASHMNG_CTRL[index].sFlh_GetConfig_Ctrl.FLAG = 1;
                        temp = pSoftConfig_Get_REP->ChipNum;
                        if(temp>MAX_CHIP_NUM)
                        {
                                #ifdef PROG_DEBUG
                                printf("ProgDataRec:FLH_GET_CONFIG_REP ChipNum>4!\r\n");
                                #endif
                                temp = 4;
                        }
                        if(temp==0)
                        {
                                #ifdef PROG_DEBUG
                                printf("ProgDataRec:FLH_GET_CONFIG_REP ChipNum==0!\r\n",temp);
                                #endif
                        }
                        sFLASHMNG_CTRL[index].sFlh_GetConfig_Ctrl.m_flh_ConfInfo.ChipNum = temp;
                        memcpy(sFLASHMNG_CTRL[index].sFlh_GetConfig_Ctrl.m_flh_ConfInfo.FpgaCfg,pSoftConfig_Get_REP->FpgaConfig,temp*4);

                        break;
                }
                case FLH_SET_VERNUM_REP:
                {
                        sFLASHMNG_CTRL[index].sFlh_SetSoftVNum_Ctrl.FLAG = 1;
                        break;
                }
                case FLH_CHANGE_VERSION_REP:
                {
                        sFLASHMNG_CTRL[index].sFlh_ChangeV_Ctrl.FLAG = 1;
                        break;
                }
                default:
                {
                        #ifdef PROG_DEBUG
                        printf("ProgDataRec:rep pkt type err!\r\n");
                        #endif
                        return;
                }
        }
}
#else

#endif

/************运行版本查询**********
*index 				-- 通道索引
*pFlh_SoftV_Ctrl	-- 版本查询参数
*ProgF				-- 状态
************************************/
BYTE ProFlhGetSoftV(BYTE index,Flh_SoftV_Ctrl* pFlh_SoftV_Ctrl, BYTE* ProgF)
{
	BYTE ret = 0xff;
        if(pFlh_SoftV_Ctrl==NULL||ProgF==NULL)
        {
                return ret;
        }
	if(pFlh_SoftV_Ctrl->SendReqFlag==0)
	{
		Prog_GetREQ temp;
		memset(&temp,0,sizeof(Prog_GetREQ));
		temp.subMode[1]=FLH_Get_SOFTV;
#ifdef BURN_VERSION				
		temp.ChipLocation = pFlh_SoftV_Ctrl->ChipLocation;
#endif
		temp.ModuleID =Progma_Para_Info_Table[index].ModuleID;
                ProgSendReqData(index,FLH_Get_SOFTV,(BYTE*)&temp,sizeof(temp));
		pFlh_SoftV_Ctrl->SendReqFlag = 0x55;
	}
	if(pFlh_SoftV_Ctrl->FLAG==1)   //get ack
	{
		*ProgF = FLH_OK;
		ret = 0;
	}
	return ret;
}

//执行文件加载下发
BYTE ProFlhBurn(BYTE index,Flh_Burn_Ctrl* pFlh_Burn_Ctrl, BYTE* ProgF)
{
        BYTE ret = 0xff;
//	WORD i;
//	BYTE temp1,temp2;
        if(pFlh_Burn_Ctrl==NULL||ProgF==NULL)
        {
                return ret;
        }
	if(pFlh_Burn_Ctrl->FLAG)
	{
		if(pFlh_Burn_Ctrl->FLAG==1)
		{			
			if(pFlh_Burn_Ctrl->SendLen>=pFlh_Burn_Ctrl->DataLen)
			{
				#ifdef PROG_DEBUG	
				printf("ProFlhBurn:flash burn done!!!\r\n");
				#endif
				*ProgF = FLH_OK;
				return 0;
			}
			if(pFlh_Burn_Ctrl->SendLen+PKT_DATA_LEN<=pFlh_Burn_Ctrl->DataLen)
			{	
				pFlh_Burn_Ctrl->CurSendLen = PKT_DATA_LEN;
			}
			else
			{
				pFlh_Burn_Ctrl->CurSendLen = pFlh_Burn_Ctrl->DataLen - pFlh_Burn_Ctrl->SendLen;
			}
			pFlh_Burn_Ctrl->m_BurnConfig.LoadDataSeq++;
			if(0 == pFlh_Burn_Ctrl->m_BurnConfig.LoadDataSeq%128)
			{
                                printf("SlotId:%d,ProFlhBurn:AllSeg:%d|CurrSeq:%d\r\n",pFlh_Burn_Ctrl->SlotID,pFlh_Burn_Ctrl->pktsum,pFlh_Burn_Ctrl->m_BurnConfig.LoadDataSeq);
			}
			BinFile_Send_REQ *ptemp=&g_ProgSendData[index][(sizeof(FLASH_MSG)-4)/2];

			memset(ptemp->Sequence,0,sizeof(ptemp->Sequence));
			ptemp->GTX = 0;
			ptemp->subMode[1] = FLH_BURNDATA;
			ptemp->ModuleID = Progma_Para_Info_Table[index].ModuleID;
#if 1
			memcpy(&ptemp->m_BurnConfig,&pFlh_Burn_Ctrl->m_BurnConfig,sizeof(BurnConfig));
#else
			temp.LoadModule = pFlh_Burn_Ctrl->LoadModule;
			temp.LoadFileSeq = pFlh_Burn_Ctrl->LoadFileSeq;
			temp.LoadDataSeq = pFlh_Burn_Ctrl->DataPktSeq;
			temp.ChipLocation = pFlh_Burn_Ctrl->ChipLocation;
			memcpy(temp.VesionInfo,pFlh_Burn_Ctrl->VersionInfo,44);
#endif		
			ptemp->DataLen[0] = PKT_DATA_LEN / 0x10000;
			ptemp->DataLen[1] = PKT_DATA_LEN & 0xffff;
                        memcpy((BYTE*)ptemp->Data,&pFlh_Burn_Ctrl->pData[pFlh_Burn_Ctrl->SendLen],pFlh_Burn_Ctrl->CurSendLen);
                        ptemp->Data[PKT_DATA_LEN/2] = GetCrc16(0,ptemp->Data,PKT_DATA_LEN,1);

#if (FMQL_DEV | DSP_M6678)		//FMQL和M6678需要转换大小端	
			WORD2MSB(ptemp->Data,PKT_DATA_LEN/2);			//大小端转换：转换为小端		
#endif					
			pFlh_Burn_Ctrl->FLAG = 0;
			ProgSendBurnData(index,FLH_BURNDATA,(BYTE*)ptemp,sizeof(BinFile_Send_REQ)+PKT_DATA_LEN);
		}
		else
		{
			switch(pFlh_Burn_Ctrl->FLAG)
			{
				case 3:
				{
					*ProgF = FLH_BURNRECVERR;
					return 0x55;
				}
				case 4:
				{
					*ProgF =FLH_BURNFILESEQERR;
					return 0x55;
				}
				case 5:
				{
					*ProgF = FLH_BURNRECVERR;
					return 0x55;
				}
				default:
				{
					*ProgF =  FLH_OTHERERR;
					return 0x55;
				}
			}
		}
		
		
		
	}
	return ret;
	
}

//读取状态
BYTE ProFlhRead(BYTE index,Flh_Read_Ctrl* pFlh_Read_Ctrl, BYTE* ProgF)
{
	BYTE ret = 0xff;
        if(pFlh_Read_Ctrl==NULL||ProgF==NULL)
        {
                return ret;
        }
	if(pFlh_Read_Ctrl->SendReqFlag==0)
	{
		BinFile_Read_REQ temp;
		memset(&temp,0,sizeof(temp));
		
		temp.subMode[1] = FLH_READ;
		temp.ModuleID =Progma_Para_Info_Table[index].ModuleID;
#ifdef BURN_VERSION				
		temp.ChipLocation = pFlh_Read_Ctrl->ChipLocation;
#endif
		temp.FileCode = pFlh_Read_Ctrl->LoadFileSeq;

#if FW_ARCH_ENDIAN_MODE 	//大端模式	
		//do nothing
#else
                temp.FileCode = pFlh_Read_Ctrl->LoadFileSeq;
                ProgSendReqData(index,FLH_READ,(BYTE*)&temp,sizeof(temp));
                pFlh_Read_Ctrl->SendReqFlag = 0x55;
                pFlh_Read_Ctrl->FLAG = 0;
#endif	
	}
	if(pFlh_Read_Ctrl->FLAG)
	{
		BinFile_Read_Status_REP TempRep;
		memset(&TempRep,0,sizeof(TempRep));
		
		TempRep.subMode[1] =  FLH_READ_STATUS_REP;
		TempRep.ModuleID = Progma_Para_Info_Table[index].ModuleID;
#ifdef BURN_VERSION				
		TempRep.ChipLocation = sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.ChipLocation;
#endif
		TempRep.FileSeq =  sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.LoadFileSeq;
		TempRep.PktSeq = sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.DataPktSeq;
#if FW_ARCH_ENDIAN_MODE 	//大端模式	
					//do nothing
#else

#endif		
		
		if(pFlh_Read_Ctrl->FLAG==1)
		{
			if(pFlh_Read_Ctrl->ReadStop==0x55)
			{
				printf("ProFlhBurn:flash read done!\r\n");
				*ProgF = FLH_OK;
				pFlh_Read_Ctrl->ReadLen = pFlh_Read_Ctrl->DataPktSeq;
				pFlh_Read_Ctrl->ReadLen = pFlh_Read_Ctrl->ReadLen*PKT_DATA_LEN;
				return 0;
			}
			pFlh_Read_Ctrl->DataPktSeq++;
			TempRep.RecvStatus =1;
			
		}
		else
		{
			TempRep.RecvStatus =2;
		}
#if FW_ARCH_ENDIAN_MODE 	//大端模式	
			//do nothing
#else		

#endif
		pFlh_Read_Ctrl->FLAG = 0;
		ProgSendReqData(index,FLH_READ_STATUS_REP,(BYTE*)&TempRep,sizeof(TempRep));
	}
	return ret;
}


//全部信息查询
BYTE ProFlhGetInfo(BYTE index,Flh_GetInfo_Ctrl* pFlh_GetInfo_Ctrl, BYTE* ProgF)
{
	BYTE ret = 0xff;
        if(pFlh_GetInfo_Ctrl==NULL||ProgF==NULL)
        {
                return ret;
        }
	if(pFlh_GetInfo_Ctrl->SendReqFlag==0)
	{
		Prog_GetREQ temp;
		temp.subMode[1]=FLH_GET_SOFTINFO;
#ifdef BURN_VERSION				
		temp.ChipLocation = pFlh_GetInfo_Ctrl->ChipLocation;
#endif
		temp.ModuleID =Progma_Para_Info_Table[index].ModuleID;

#if FW_ARCH_ENDIAN_MODE 	//大端模式	
		//do nothing
#endif	
		ProgSendReqData(index,FLH_GET_SOFTINFO,(BYTE*)&temp,sizeof(temp));
		pFlh_GetInfo_Ctrl->SendReqFlag = 0x55;
	}
	if(pFlh_GetInfo_Ctrl->FLAG==1)   //get ack
	{
		*ProgF = FLH_OK;
		#ifdef PROG_DEBUG	
		printf("ProFlhGetInfo:get info done!\r\n");
		#endif
		ret = 0;
	}
	return ret;
}

//运行配置参数下发
BYTE ProFlhSetConfig(BYTE index,Flh_SetConfig_Ctrl* pFlh_SetConfig_Ctrl, BYTE* ProgF)
{
	BYTE ret = 0xff;
        if(pFlh_SetConfig_Ctrl==NULL||ProgF==NULL)
        {
                return ret;
        }
	if(pFlh_SetConfig_Ctrl->SendReqFlag==0)
	{
		SendProgSetReq(Progma_Para_Info_Table[index].ModuleID,  pFlh_SetConfig_Ctrl->ChipLocation, index,FLH_SET_CONFIG,&pFlh_SetConfig_Ctrl->m_flh_ConfInfo);
		pFlh_SetConfig_Ctrl->SendReqFlag = 0x55;
	}
	if(pFlh_SetConfig_Ctrl->FLAG==1)   //get ack
	{
		*ProgF = FLH_OK;
		#ifdef PROG_DEBUG	
		printf("ProFlhSetConfig:set config done!\r\n");
		#endif
		ret = 0;
	}
	return ret;
}

//运行配置参数获取
BYTE ProFlhGetConfig(BYTE index,Flh_GetConfig_Ctrl* pFlh_GetConfig_Ctrl, BYTE* ProgF)
{
	BYTE ret = 0xff;
        if(pFlh_GetConfig_Ctrl==NULL||ProgF==NULL)
        {
                return ret;
        }
	if(pFlh_GetConfig_Ctrl->SendReqFlag==0)
	{
		Prog_GetREQ temp;
		memset(&temp,0,sizeof(temp));
		
		temp.subMode[1] = FLH_GET_CONFIG;
		temp.ModuleID =Progma_Para_Info_Table[index].ModuleID;
#ifdef BURN_VERSION				
		temp.ChipLocation = pFlh_GetConfig_Ctrl->ChipLocation;
#endif
		ProgSendReqData(index,FLH_GET_CONFIG,(BYTE*)&temp,sizeof(temp));
		pFlh_GetConfig_Ctrl->SendReqFlag = 0x55;
	}
	if(pFlh_GetConfig_Ctrl->FLAG==1)   //get ack
	{
		*ProgF = FLH_OK;
		#ifdef PROG_DEBUG	
		printf("ProFlhGetConfig:get config done!\r\n");
		#endif
		ret = 0;
	}
	return ret;
}

//版本数下发
BYTE ProFlhSetSoftVNum(BYTE index,Flh_SetSoftVNum_Ctrl* pFlh_SetSoftVNum_Ctrl, BYTE* ProgF)
{
	BYTE ret = 0xff;
	if(pFlh_SetSoftVNum_Ctrl==NULL||ProgF==NULL)
	{
		return ret;
	}
	if(pFlh_SetSoftVNum_Ctrl->SendReqFlag==0)
	{
		SendProgSetReq( Progma_Para_Info_Table[index].ModuleID,  pFlh_SetSoftVNum_Ctrl->ChipLocation, index,FLH_SET_VERNUM,&pFlh_SetSoftVNum_Ctrl->m_flh_ConfInfo);
		pFlh_SetSoftVNum_Ctrl->SendReqFlag = 0x55;
	}
	if(pFlh_SetSoftVNum_Ctrl->FLAG==1)   //get ack
	{
		*ProgF = FLH_OK;
		#ifdef PROG_DEBUG	
		printf("ProFlhSetSoftVNum:set version num done!\r\n");
		#endif
		ret = 0;
	}
	return ret;
}
//版本热切换
BYTE ProFlhChangeV(BYTE index,Flh_ChangeV_Ctrl* pFlh_ChangeV_Ctrl, BYTE* ProgF)
{
    BYTE ret = 0xff;
    if(pFlh_ChangeV_Ctrl==NULL||ProgF==NULL)
    {
            return ret;
    }
    if(pFlh_ChangeV_Ctrl->SendReqFlag==0)
    {
            SendProgSetReq( Progma_Para_Info_Table[index].ModuleID,  pFlh_ChangeV_Ctrl->ChipLocation, index,FLH_CHANGE_VERSION,&pFlh_ChangeV_Ctrl->m_flh_ConfInfo);
            pFlh_ChangeV_Ctrl->SendReqFlag = 0x55;
    }
    if(pFlh_ChangeV_Ctrl->FLAG==1)   //get ack
    {
            *ProgF = FLH_OK;
            #ifdef PROG_DEBUG
            printf("ProFlhChangeV:change version done!\r\n");
            #endif
            ret = 0;
    }
    return ret;
}

/************固化管理***************
*index 				-- 通道索引
************************************/
void ProgFlhMng(BYTE index)
{
	BYTE Flag;
	FLASHMNG_CTRL* pFlhmsg=&sFLASHMNG_CTRL[index];
	
        if(index>MODULE_NUM)
        {
                return;
        }

	ProgDateRecv(index);
	
	switch(pFlhmsg->bFlhMngSta)
	{
		case FLH_IDLESTA:
		{
			break;
		}
		case FLH_GETSOFTVSTA:	//运行版本查询
		{
			Flag = ProFlhGetSoftV(index,&pFlhmsg->sFlh_SoftV_Ctrl,&pFlhmsg->bFlhProF);
			if(Flag==0||Flag==0x55)
			{
				pFlhmsg->bFlhMngSta = FLH_IDLESTA;
			}
			break;
		}
		case FLH_BURNSTA:		//执行文件加载下发
		{
			Flag = ProFlhBurn(index,&pFlhmsg->sFlh_Burn_Ctrl,&pFlhmsg->bFlhProF);
			if(Flag==0||Flag==0x55)
			{
				pFlhmsg->bFlhMngSta = FLH_IDLESTA;
			}
			break;
		}
		case FLH_READSTA:		//读取状态
		{
			Flag = ProFlhRead(index,&pFlhmsg->sFlh_Read_Ctrl,&pFlhmsg->bFlhProF);
			if(Flag==0||Flag==0x55)
			{
				pFlhmsg->bFlhMngSta = FLH_IDLESTA;
			}
			break;
		}
		case FLH_GETINFOSTA:	//全部信息查询	
		{
			Flag = ProFlhGetInfo(index,&pFlhmsg->sFlh_GetInfo_Ctrl,&pFlhmsg->bFlhProF);
			if(Flag==0||Flag==0x55)
			{
				pFlhmsg->bFlhMngSta = FLH_IDLESTA;
			}
			break;
		}
		case FLH_SETCFGSTA:		//运行配置参数下发
		{
			Flag = ProFlhSetConfig(index, &pFlhmsg->sFlh_SetConfig_Ctrl, &pFlhmsg->bFlhProF);
			if(Flag==0||Flag==0x55)
			{
				pFlhmsg->bFlhMngSta = FLH_IDLESTA;
			}
			break;
		}
		case FLH_GETCFGSTA:		//运行配置参数获取
		{
			Flag = ProFlhGetConfig(index,&pFlhmsg->sFlh_GetConfig_Ctrl,&pFlhmsg->bFlhProF);
			if(Flag==0||Flag==0x55)
			{
				pFlhmsg->bFlhMngSta = FLH_IDLESTA;
			}
			break;
		}
		case FLH_SETVNUMSTA:	//版本数下发
		{
			Flag = ProFlhSetSoftVNum(index,&pFlhmsg->sFlh_SetSoftVNum_Ctrl,&pFlhmsg->bFlhProF);
			if(Flag==0||Flag==0x55)
			{
				pFlhmsg->bFlhMngSta = FLH_IDLESTA;
			}
			break;
		}case FLH_CHGEVSTA:		//版本热切换
		{
			Flag = ProFlhChangeV(index,&pFlhmsg->sFlh_ChangeV_Ctrl,&pFlhmsg->bFlhProF);
			if(Flag==0||Flag==0x55)
			{
				pFlhmsg->bFlhMngSta = FLH_IDLESTA;
			}
			break;
		}
		default:
		{
			#ifdef PROG_DEBUG	
			printf("ProgFlhMng:flash status err!\r\n");
			#endif	
			pFlhmsg->bFlhMngSta = FLH_IDLESTA;   //add 状态错误退出此次快烧
			return;
		}
		
	}

	if(1 == pFlhmsg->bFlhOverF)
	{
		pFlhmsg->wTimeOverCnt++;
        usleep(1 * 1000);
		if(pFlhmsg->wTimeOverCnt >= FLH_MAXTIMEOVER)
		{
			pFlhmsg->bFlhOverF = 0;
			pFlhmsg->bFlhMngSta = FLH_IDLESTA;
			pFlhmsg->bFlhProF = FLH_OVERTIME;
//#ifdef PROG_DEBUG	
			printf("ProgFlhMng:flash wait ack overtime!\r\n");
//#endif			
		}
	}
}

////固化管理后台处理任务
void ProgFlhMngPro(void)
{
	BYTE Index;
	for(Index=0;Index<16;Index++)//#define PROGMA_CHAN_NUM			16
	{
		if(FLH_IDLESTA == sFLASHMNG_CTRL[Index].bFlhMngSta){
			continue;
		}
		ProgFlhMng(Index);
	}
}

//加载管理状态获取
BYTE ProgFlhMngStaGet(WORD CANID)
{
	BYTE index = FindParaIndex(CANID);

	if(index==0xff)
	{
		#ifdef PROG_DEBUG	
		printf("ProFlhStartGetSoftV:canid err\r\n");
		#endif			
		return 0xff;
	}
	if(sFLASHMNG_CTRL[index].bFlhMngSta!=FLH_IDLESTA)
	{
		#ifdef PROG_DEBUG	
//		printf("ProFlhStartGetSoftV:flash status busy\r\n");
		#endif			
                return 0xff;
	}
	return index;
}
//Flash操作状态获取
BYTE ProgFlhProFGet(WORD CANID)
{
	BYTE index = FindParaIndex(CANID);
		if(index==0xff)
		{
			#ifdef PROG_DEBUG	
			printf("ProFlhStartGetSoftV:canid err\r\n");
			#endif			
			return 0xff;
		}
	return sFLASHMNG_CTRL[index].bFlhProF;
}

/************软件版本状态查询***************
*CANID 				-- CAN ID，对应槽位号
*ChipLocation		-- 载扣板标示，1--载板，2--扣板（目前只有航空3.0有载扣板的需求）
******************************************/
BYTE ProFlhStartGetSoftV(WORD CANID, BYTE ChipLocation)
{
	BYTE index = ProgFlhMngStaGet(CANID);
	if(index==0xff)
	{
		printf("ProFlhStartGetSoftV:ChanBusy!\r\n");
		return 0xff;
	}
	sFLASHMNG_CTRL[index].bFlhMngSta = FLH_GETSOFTVSTA;
	sFLASHMNG_CTRL[index].bFlhProF = FLH_WORKING;
	memset(&sFLASHMNG_CTRL[index].sFlh_SoftV_Ctrl,0,sizeof(sFLASHMNG_CTRL[index].sFlh_SoftV_Ctrl));
	sFLASHMNG_CTRL[index].sFlh_SoftV_Ctrl.FLAG =0;
	sFLASHMNG_CTRL[index].sFlh_SoftV_Ctrl.ChipLocation = ChipLocation;
	
	return index;
	
}

/****************版本备份*********************
*CANID		  槽位号 	 				物理槽位号
*ChipLocation 载扣板标示					1--载板，2-扣板
*pConfig      文件状态信息    
*DataLen      文件长度  				      
*pData	  	  备份回传地址空间
****************************************************/
BYTE ProFlhStartBurn(WORD CANID, BYTE ChipLocation, BYTE* pConfig, DWORD DataLen, BYTE* pData)
{	
	BYTE index = ProgFlhMngStaGet(CANID);
//	BurnConfig* ptemp = (BurnConfig*)pConfig;
	if(index==0xff||DataLen==0||pData==NULL||pConfig==NULL||DataLen>MAX_FILE_LEN)
	{
		printf("ProFlhStartBurn:para err\r\n");
		return 0xff;
	}
	sFLASHMNG_CTRL[index].bFlhMngSta = FLH_BURNSTA;
	sFLASHMNG_CTRL[index].bFlhProF = FLH_WORKING;
	memset(&sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl,0,sizeof(sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl));
	sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.FLAG =1;
//	sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.DataPktSeq =0;

	sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.SlotID = CANID;
	sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.DataLen = DataLen;
	sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.pktsum = (DataLen%PKT_DATA_LEN==0)?(DataLen/PKT_DATA_LEN):(DataLen/PKT_DATA_LEN+1);	
	sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.pData = pData;
	
        printf("ProFlhStartBurn Burn Allpktsum:%d\r\n",sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.pktsum);
#if 1
	memcpy(&sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.m_BurnConfig,pConfig,sizeof(BurnConfig));
#else
	sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.ChipLocation = ChipLocation;
	sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.LoadFileSeq = ptemp->LoadFileSeq;
	sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.LoadModule = ptemp->LoadModule;
	memcpy(sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.VersionInfo,ptemp->VesionInfo,44);
#endif	
	return index;
}

/****************版本备份*********************
*CANID		  槽位号 	 物理槽位号
*ChipLocation 载扣板标示，1--载板，2-扣板
*FileCode     备份码      
*pData	  	  备份回传地址空间
****************************************************/
BYTE ProFlhStartRead(WORD CANID, BYTE ChipLocation,WORD FileCode,BYTE* pData)
{
	BYTE index = ProgFlhMngStaGet(CANID);
	
	if(index==0xff||pData==NULL)
	{
		printf("ProFlhStartRead:ChanBusy!\r\n");
		return 0xff;
	}
	sFLASHMNG_CTRL[index].bFlhMngSta = FLH_READSTA;
	sFLASHMNG_CTRL[index].bFlhProF = FLH_WORKING;
	memset(&sFLASHMNG_CTRL[index].sFlh_Read_Ctrl,0,sizeof(sFLASHMNG_CTRL[index].sFlh_Read_Ctrl));
	sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.ChipLocation = ChipLocation;
	sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.DataPktSeq = 1;
	sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.LoadFileSeq = FileCode;
	sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.pData = pData;
	
	return index;
}

/****************全部信息查询*********************
*CANID        槽位号      物理槽位号
*ChipLocation 载扣板标示，1--载板，2-扣板
****************************************************/
BYTE ProFlhStartGetAllInfo(WORD CANID, BYTE ChipLocation)
{
	
	BYTE index = ProgFlhMngStaGet(CANID);
	if(index==0xff)
	{
		printf("ProFlhStartGetInfo:ChanBusy!\r\n");
		return 0xff;
	}
	sFLASHMNG_CTRL[index].bFlhMngSta = FLH_GETINFOSTA;
	sFLASHMNG_CTRL[index].bFlhProF = FLH_WORKING;
	memset(&sFLASHMNG_CTRL[index].sFlh_GetInfo_Ctrl,0,sizeof(sFLASHMNG_CTRL[index].sFlh_GetInfo_Ctrl));
	sFLASHMNG_CTRL[index].sFlh_GetInfo_Ctrl.FLAG =0;
	sFLASHMNG_CTRL[index].sFlh_GetInfo_Ctrl.ChipLocation = ChipLocation;
	
	return index;
	
}
/****************运行配置信息下发*********************
*CANID        模块内部FPGA芯片号      bit15~8为通道号, bit7~0为FPGA号
*ChipLocation 载扣板标示，1--载板，2-扣板
*pConfig      运行配置信息
****************************************************/
BYTE ProFlhStartSetConfig(WORD CANID, BYTE ChipLocation, BYTE* pConfig)
{
	BYTE index = ProgFlhMngStaGet(CANID);
	SetConfig* ptemp = (SetConfig*)pConfig;
	
	if(index==0xff||ptemp==NULL)
	{
		printf("ProFlhStartSetConfig:ChanBusy!\r\n");
		return 0xff;
	}
	if(ptemp->ChipNum>4)
	{
		#ifdef PROG_DEBUG	
		printf("ProFlhStartSetConfig:chipnum>4\r\n");
		#endif
		ptemp->ChipNum = 4;
	}
	sFLASHMNG_CTRL[index].bFlhMngSta = FLH_SETCFGSTA;
	sFLASHMNG_CTRL[index].bFlhProF = FLH_WORKING;
	memset(&sFLASHMNG_CTRL[index].sFlh_SetConfig_Ctrl,0,sizeof(sFLASHMNG_CTRL[index].sFlh_SetConfig_Ctrl));
	sFLASHMNG_CTRL[index].sFlh_SetConfig_Ctrl.FLAG = 0;
	sFLASHMNG_CTRL[index].sFlh_SetConfig_Ctrl.ChipLocation = ChipLocation;
	memcpy(&sFLASHMNG_CTRL[index].sFlh_SetConfig_Ctrl.m_flh_ConfInfo.ChipNum, &ptemp->ChipNum, 4*ptemp->ChipNum+2);
	return index;
	
}
/****************运行配置信息获取***********************
*CANID        槽位号      物理槽位号
*ChipLocation 载扣板标示，1--载板，2-扣板
*******************************************************/
BYTE ProFlhStartGetConfig(WORD CANID, BYTE ChipLocation)
{
	BYTE index = ProgFlhMngStaGet(CANID);
	if(index==0xff)
	{
		printf("ProFlhStartGetConfig:ChanBusy!\r\n");
		return index;
	}
	sFLASHMNG_CTRL[index].bFlhMngSta = FLH_GETCFGSTA;
	sFLASHMNG_CTRL[index].bFlhProF = FLH_WORKING;
	memset(&sFLASHMNG_CTRL[index].sFlh_GetConfig_Ctrl,0,sizeof(sFLASHMNG_CTRL[index].sFlh_GetConfig_Ctrl));
	sFLASHMNG_CTRL[index].sFlh_GetConfig_Ctrl.FLAG =0;
	sFLASHMNG_CTRL[index].sFlh_GetConfig_Ctrl.ChipLocation = ChipLocation;
	
	return index;
}
/****************版本信息下发***********************
*CANID        槽位号      物理槽位号
*ChipLocation 载扣板标示，1--载板，2-扣板
*pConfig      版本配置信息
****************************************************/
BYTE ProFlhStartSetSoftVNum(WORD CANID, BYTE ChipLocation, BYTE* pConfig)
{
	BYTE index = ProgFlhMngStaGet(CANID);
	
	SetConfig* ptemp = (SetConfig*)pConfig;
	if(index==0xff||ptemp==NULL)
	{
		printf("ProFlhStartSetSoftVNum:ChanBusy!\r\n");
		return 0xff;
	}
	if(ptemp->ChipNum>4)
	{
		#ifdef PROG_DEBUG	
		printf("ProFlhStartSetConfig:chipnum>4\r\n");
		#endif
		ptemp->ChipNum = 4;
	}
	sFLASHMNG_CTRL[index].bFlhMngSta = FLH_SETVNUMSTA;
	sFLASHMNG_CTRL[index].bFlhProF = FLH_WORKING;
	memset(&sFLASHMNG_CTRL[index].sFlh_SetSoftVNum_Ctrl,0,sizeof(sFLASHMNG_CTRL[index].sFlh_SetSoftVNum_Ctrl));
	sFLASHMNG_CTRL[index].sFlh_SetSoftVNum_Ctrl.FLAG = 0;
	sFLASHMNG_CTRL[index].sFlh_SetSoftVNum_Ctrl.ChipLocation = ChipLocation;
	memcpy(&sFLASHMNG_CTRL[index].sFlh_SetSoftVNum_Ctrl.m_flh_ConfInfo.ChipNum, &ptemp->ChipNum,4*ptemp->ChipNum+2);
	return index;
}
/****************运行版本热切换*********************
*CANID        槽位号      物理槽位号
*ChipLocation 载扣板标示，1--载板，2-扣板
*pConfig      运行配置信息
****************************************************/
BYTE ProFlhStartChangeVNum(WORD CANID, BYTE ChipLocation, BYTE* pConfig)
{
	BYTE index = ProgFlhMngStaGet(CANID);
	SetConfig* ptemp = (SetConfig*)pConfig;

	if(index==0xff||ptemp==NULL)
	{
		printf("ProFlhStartChangeVNum:ChanBusy!\r\n");
		return 0xff;
	}
	if(ptemp->ChipNum>4)
	{
		#ifdef PROG_DEBUG	
		printf("ProFlhStartSetConfig:chipnum>4\r\n");
		#endif
		ptemp->ChipNum = 4;
	}
	sFLASHMNG_CTRL[index].bFlhMngSta = FLH_CHGEVSTA;
	sFLASHMNG_CTRL[index].bFlhProF = FLH_WORKING;
	memset(&sFLASHMNG_CTRL[index].sFlh_ChangeV_Ctrl,0,sizeof(sFLASHMNG_CTRL[index].sFlh_ChangeV_Ctrl));
	sFLASHMNG_CTRL[index].sFlh_ChangeV_Ctrl.FLAG = 0;
	sFLASHMNG_CTRL[index].sFlh_ChangeV_Ctrl.ChipLocation = ChipLocation;
	memcpy(&sFLASHMNG_CTRL[index].sFlh_ChangeV_Ctrl.m_flh_ConfInfo.ChipNum, &ptemp->ChipNum,4*ptemp->ChipNum+2);

	return index;
}

//版本信息获取
BYTE* ProgFlhSoftVGet(WORD CANID)
{
	BYTE index = ProgFlhMngStaGet(CANID);
	if(index==0xff)
	{
		return NULL;
	}
	return (BYTE*)&sFLASHMNG_CTRL[index].sFlh_SoftV_Ctrl.SoftVInfo;
}
 //全部信息获取
 BYTE* ProgFlhAllInfoGet(WORD CANID)
 {
	 BYTE index = ProgFlhMngStaGet(CANID);
	 if(index==0xff)
	 	{
	 		return NULL;
	 	}
	 return (BYTE*)&sFLASHMNG_CTRL[index].sFlh_GetInfo_Ctrl.m_Flh_AllInfo;
 }
 //运行配置信息获取
 BYTE* ProgFlhConfigGet(WORD CANID)
 {
	 BYTE index = ProgFlhMngStaGet(CANID);
	 if(index==0xff)
	 	{
	 		return NULL;
	 	}
	 return (BYTE*)&sFLASHMNG_CTRL[index].sFlh_GetConfig_Ctrl.m_flh_ConfInfo;
 }
 //备份回读数据获取
 BYTE* ProgFlhReadResGet(WORD CANID,DWORD* FileLen)
 {
	 BYTE index = ProgFlhMngStaGet(CANID);
	 if(index==0xff)
	 	{
	 		return NULL;
	 	}
	 *FileLen = sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.ReadLen;
	 return sFLASHMNG_CTRL[index].sFlh_Read_Ctrl.VersionInfo;
 }

BYTE respFlhStatus(BYTE index, WORD flag)
{
    if(0xff != index)
    {
        flag = 1;
        ProgWrite(index, Progma_Para_Info_Table[index].ModuleID,Progma_Para_Info_Table[index].ReadFlagClearADDR,&flag,1);
        return 1;
    }
    else
    {
        return 0;
    }
}
