#include "p2sDevInfo.h"
#include "p2sFunc.h"
// #include "swiApi.h"

// 版本号
const char *__sf2064_p2s_version__ = "1.4";

extern int RioWriteDataL(unsigned short srcId, unsigned short logicId, const int offset, const char *pData, int size);
extern int RioReadDataL(unsigned short srcId, unsigned short logicId, const int offset, char *pBuf, const int size);
extern int p2sRioMrd(int channel, unsigned short dstid, int hop, int reg);
extern int p2sRioMwr(int channel, unsigned short dstid, unsigned int hop, unsigned int reg, unsigned int regv);
extern int p2sRioDbSend(unsigned short srcId, unsigned short dstid, unsigned short dbVal);

int mw(int channel, int destId, int hop, unsigned int offset, unsigned int val)
{
    return p2sRioMwr(channel, destId, hop, offset, val);
}

int mr(int channel, int destId, int hop, unsigned int offset, unsigned int *pVal)
{
    int regv = p2sRioMrd(channel, destId, hop, offset);
    if (regv == ERROR)
    {
        *pVal = regv;
        return ERROR;
    }
    *pVal = regv;
    return OK;
}

/*
 *函数功能: 配置RapidIO网络中CPU节点的逻辑�?
 *输入参数: logicId,�?标节点logic ID
 *函数返回: 0,成功	其它,失败
 *实现约束:
 *使用约束:	RioSetLogicId应�?�在Master/client config之前
 *
 */
int RioSetLogicId(int channel, unsigned short logicId)
{
    return rioSetLocalLgcId(channel, logicId);
}

void SetRioDmaMode(void)
{
    printf("@@\n");
    return;
}

/*
 *封�?�发送门铃接口函�?
 */
int rioDbSend(unsigned short srcId, unsigned short dstid, unsigned short dbVal)
{
    unsigned short sdDb = ((dbVal >> 8) | (dbVal << 8));
    return p2sRioDbSend(srcId, dstid, sdDb);
}

int Vx7_0_RioMasterConfig(unsigned short frameId, unsigned short minId, unsigned short maxId)
{
    // return RioMasterConfig(frameId,minId,maxId);
    return 0;
}

int Vx7_0_RioInitialize(void *dbHook, void *msgHook, void *dataHook, void *eventHook)
{
    // return RioInitialize(dbHook,msgHook,dataHook,eventHook);
    return 0;
}

int Vx7_0_RioWriteDataL(unsigned short srcId, unsigned short logicId, const int offset, const char *pData, const int size)
{
    return RioWriteDataL(srcId, logicId, offset, pData, size);
}

int Vx7_0_RioReadDataL(unsigned short srcId, unsigned short logicId, const int offset, char *pBuf, const int size)
{
    return RioReadDataL(srcId, logicId, offset, pBuf, size);
}

int Vx7_0_RioSetLogicId(int channel, unsigned short logicId)
{
    return RioSetLogicId(channel, logicId);
}

/*
 *函数功能: 门铃发送接�?
 *输入参数: logicId，节点逻辑ID
 *		data，待发送的门铃数据
 *函数返回: 0,成功	其它,失败
 *实现约束:
 */
int RioSendDoorbellL(unsigned short channel, unsigned short logicId, unsigned short data)
{
    unsigned short rioid = getRioidL(channel, logicId);
    if (!rioid)
    {
        printf("err-rioid:x%x\r\n", rioid);
        return -1;
    }
    return rioDbSend(channel, rioid, data);
}

/*
维护包读写函数再次封装,方便手动调用
*/
int rioMr(int channel, unsigned short dstid, int hop, int reg)
{
    return p2sRioMrd(channel, dstid, hop, reg);
}

/*
 *打印FPGA内部ip寄存器
 */
int showFpgaRioIpReg(unsigned short channel)
{
    printf("reg:0x0 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x0));
    printf("reg:0x04 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x04));
    printf("reg:0x08 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x08));
    printf("reg:0x0c val:0x%08x\n", rioMr(channel, 0xff, 0, 0x0c));
    printf("reg:0x10 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x10));
    printf("reg:0x14 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x14));
    printf("reg:0x18 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x18));
    printf("reg:0x1c val:0x%08x\n", rioMr(channel, 0xff, 0, 0x1c));
    printf("reg:0x4c val:0x%08x\n", rioMr(channel, 0xff, 0, 0x4c));
    printf("reg:0x58 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x58));
    printf("reg:0x5c val:0x%08x\n", rioMr(channel, 0xff, 0, 0x5c));
    printf("reg:0x60 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x60));
    printf("reg:0x64 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x64));
    printf("reg:0x68 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x68));
    printf("reg:0x6c val:0x%08x\n", rioMr(channel, 0xff, 0, 0x6c));
    printf("reg:0x100 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x100));
    printf("reg:0x120 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x120));
    printf("reg:0x124 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x124));
    printf("reg:0x13c val:0x%08x\n", rioMr(channel, 0xff, 0, 0x13c));
    printf("reg:0x140 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x140));
    printf("reg:0x144 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x144));
    printf("reg:0x148 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x148));
    printf("reg:0x154 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x154));
    printf("reg:0x158 val:0x%08x\n", rioMr(channel, 0xff, 0, 0x158));
    printf("reg:0x15c val:0x%08x\n", rioMr(channel, 0xff, 0, 0x15c));
    return OK;
}

char getK7Temp(double *temprature)
{
    int regVal = 0;

    regVal = pcieRdReg(0x10020);
    regVal &= 0xFFF;
    *temprature = (double)regVal;

    *temprature *= 503.975;
    *temprature /= 4096;
    *temprature -= 273.15;

    if (*temprature)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

extern unsigned int getoutbAddr(void);
int RioInitialize(void)
{
    int rioId, lgcId;
    int val, link;
    int statusCnt;

    // 1. 初始化步骤一，打开p2s设备
    initP2s();
    getoutbAddr();
    printf("finish init!\r\n");
    // 2. 初始v7
    initV7();

    // 3. 初始化步骤二，配置FPGA裸核
    p2s_pcieRequstIdSet(0x300);
    printf("finish p2s_pcieRequstIdSet!\r\n");

    for (int channel = 0; channel < 8; channel++)
    {
        initChannel(channel, channel);
        usleep(1000);

        MAINT_RD_REG(channel, 0x22, val);
        printf("channel:%d,val:0x%x\r\n", channel, val);
        // 判断CPU模块和29模块是否建链, 如果建链再继续初始化，否则结束初始化
        link = ((val >> 8) & 0x3);

        if (link == 3)
        {
            printf("link up\r\n");

            printf("finish initChannel!\r\n");
            // 为每个CPU板内部的srio模块分配逻辑ID，并建立lgcId和rioId之间的映射关系
            initRioIdL(channel, channel, 0xe0 | channel, 0x0);
            printf("finish initRioIdL!\r\n");

            int port;
            if (channel == 4 || channel == 5)
            {
                //                continue;
                for (statusCnt = 4; statusCnt > 0; statusCnt--)
                {
                    /* 如果cpu板和1800通信异常，复位ip核和1800 */
                    if (mr(channel, 0xff, 1, 0x158 + 0x20 * 4, (unsigned int *)&val) == 0 || (val & 0xfffffc))
                    {
                        printf("reset cpu srio ip core and 1800!\r\n");
                        p2sRioOutputRst(channel);
                        usleep(100 * 1000);
                        rioSwiPortReset(channel, 0xff, 1, 0);
                        rioSwiPortReset(channel, 0xff, 1, 12);
                        rioSwiPortReset(channel, 0xff, 1, 16);
                        usleep(100 * 1000);

                        initChannel(channel, channel);
                        printf("after reset finish initChannel!\r\n");

                        // 复位FPGA的srio模块后，重新绑定每个通道的inbound
                        // if (p2sRioInboundInit(channel) == 0)
                        // {
                        //     printf("ERR:    get NO.%d init p2s inbound register FAILED\n\n", channel);
                        // }
                        // else
                        // {
                        //     mapInb2Srio(channel, channel);
                        // }
                    }
                }
                for (port = 0; port < 18; port++)
                {
                    if ((port == 0) || (port == 12) || (port == 16))
                    {
                        if (mr(channel, 0xff, 1, 0x158 + 0x20 * port, (unsigned int *)&val) == 0 || (val & 0xfffffc))
                        {
                            printf("val:%x\r\n", val);
                            mw(channel, 0xff, 1, 0x158 + 0x20 * port, 0xffffffff);
                            rioSwiPortReset(channel, 0xff, 1, 0);
                            rioSwiPortReset(channel, 0xff, 1, 12);
                            rioSwiPortReset(channel, 0xff, 1, 16);
                            usleep(100 * 1000);

                            printf("reset port!");
                            break;
                        }
                    }
                }

                // 为CPU板内部的srio模块分配逻辑ID，并建立lgcId和rioId之间的映射关系
                initRioIdL(channel, channel, 0xe0 | channel, 0x0);
                printf("after reset finish initRioIdL!\r\n");

                // 扫链
                rioShowLinkStatus(channel);
                printf("finish rioShowLinkStatus!\r\n");
                srioInit(channel);
                printf("finish srioInit!\r\n");
            }
            else
            {
#if 0
		p2sRioOutputRst(channel);
                usleep(100 * 1000);
                initChannel(channel, channel);
#endif

                // 映射每个解调板内部的v7的rioId和lgcId
                for (int idx = 0; idx < 5; idx++)
                {
                    rioId = (channel << 4 | idx);
                    lgcId = 0x9 + idx;
                    initRioIdL(channel, rioId, lgcId, 0x0);
                }
            }
        }
        else
        {
            printf("link down\r\n");
        }
    }

    printf("INFO:    RIOThread init success!\r\n");
    return 0;
}

int inboundInitialize(int mode, int cjBufCnt, int jtBufCnt)
{
    int i;
    unsigned char chanId[CHAN_NUM];
    unsigned int node[NODE_NUM];

    // 3. 初始化每条通道的id
    for (i = 0; i < CHAN_NUM; i++)
    {
        chanId[i] = i;
    }

    // 4. 初始化node号
    for (i = 0; i < NODE_NUM; i++)
    {
        node[i] = i;
    }

    // 5. 初始化每条通道的inbound空间
    initFpgaInbRegs(CHAN_NUM, chanId);

    // 6. 开启FPGA端缓冲覆盖计数
    for (i = 0; i < NODE_NUM - 1; i++)
    {
        if (i == 4 || i == 5)
        {
            // 采集板
            setDataBufferCount(node[i], cjBufCnt);
            continue;
        }

        // 解调板
        setDataBufferCount(node[i], jtBufCnt);
    }

    // 7. 使能对端数据接收模式
    for (i = 0; i < NODE_NUM - 1; i++)
    {
        initDataXRegs(node[i], mode, 0, 0, 0, 0);
    }

    printf("INFO:    PCIE init success!\r\n");
}

// 初始化指定通道导SRIO并从新建连(f3版本切换后需要从新LINK)
int RIO_Channel_n_Init(unsigned char channel)
{
    int rioId, lgcId;
    int val, link;
    unsigned short rioid;

    MAINT_RD_REG(channel, 0x22, val);
    printf("channel:%d,val:0x%x\r\n", channel, val);
    link = ((val >> 8) & 0x3);
    if (link == 3) // link了才读
    {
        printf("link up\r\n");

        initChannel(channel, channel);
        printf("finish initChannel!\r\n");
        // 为每个CPU板内部的srio模块分配逻辑ID，并建立lgcId和rioId之间的映射关系
        initRioIdL(channel, channel, 0xe0 | channel, 0x0);
        printf("finish initRioIdL!\r\n");

        // 映射每个解调板内部的v7的rioId和lgcId
        for (int idx = 0; idx < 5; idx++)
        {
            rioId = (channel << 4 | idx);
            lgcId = 0x9 + idx;
            initRioIdL(channel, rioId, lgcId, 0x0);
        }
    }
    return 0;
}

#define ASSERT_INITIALIZE(n)                                    \
    {                                                           \
        if (n)                                                  \
        {                                                       \
            printf("INFO:    PCIE HAS BEEN INITIAL!\r\n");      \
            printf("INFO:    RIOThread HAS BEEN INITIAL!\r\n"); \
            return;                                             \
        }                                                       \
        else                                                    \
        {                                                       \
            printf("INFO:    START CPU BOARD INITIAL!!!!\r\n"); \
            n = 1;                                              \
        }                                                       \
    }

/* @name: boardInitialize
 * @mode:1 - test mode; 0 - regular mode(external data source)
 * @cjBufCnt: cj board. buffer count
 * @jtBufCnt: jt board. buffer count
 * @flag:     0 - dont init ibound; 1 - init inbound
 */
void boardInitialize(int mode, int cjBufCnt, int jtBufCnt, unsigned char flag)
{
    static int rioInitFlag = 0;

#if 0
    if (rioInitFlag)
    {
        printf("INFO:    PCIE init success!\r\n");
        printf("INFO:    RIOThread init success!\r\n");

        return ;
    }
    else
    {
        rioInitFlag = 1;
    }
#else
    ASSERT_INITIALIZE(rioInitFlag);
#endif

    int i = 0;

    RioInitialize();
    if (flag)
    {
        for (; i < NODE_NUM; i++)
        {
            // clearInboundRegs(i);
        }

        inboundInitialize(mode, cjBufCnt, jtBufCnt);
    }
}

void showP2SLibVersion(void)
{
    printf("-\n libP2S.so VERISON NO:v%s\n", __sf2064_p2s_version__);
    printf(" libP2S.so BUILD TIME:%s %s\n", __DATE__, __TIME__);
}
