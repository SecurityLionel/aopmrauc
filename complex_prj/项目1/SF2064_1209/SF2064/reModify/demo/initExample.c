/* @门铃协议：门铃值用户自定义
 *
 * @brief: 底层驱动申请了8片256MB的DDR内存空间来存储解调板和采集板NWrite的数据，8片内存空间的索引号index:0～7, 建议和通道号channel: 0～7一一对应。
 *         每一片DDR内存空间支持划分为若干片的buffer，满足1）count * bufferSize <= 256MB；2）bufferSize4字节对齐; 3）调用
 *         解析门铃得到DDR内存的索引号index和buffer编号，拷贝源地址 = getInbVirtAddr(index) + buffer编号 x bufferSize。
 */

/* 头文件: 新增 */
#include "dataTrans.h"

/* 新增接口 */

/* @brief: 使能指定通道传输功能
 * @chan: 通道号0～6
 * @en  : 0关闭。1使能
 */
void enDataTrans(unsigned int chan, unsigned int en);

/* @brief: 初始化底层寄存器
 * @node: 通道号0～6
 * @mode: 0正常模式。1测试模式
 * @srcId: 源ID（测试模式用）
 * @dstId: 目的ID（测试模式用）
 * @timeInterval: （测试模式用）
 * @pkgNum:（测试模式用）
 */
int initDataXRegs(unsigned int node, unsigned int mode, unsigned short srcId, unsigned short dstId, unsigned long timeInterval, unsigned int pkgNum);

/* @brief: 设置当前通道使用的buffer数量cnt(把256MBDDR空间均分为cnt片buffer)
 * @chan: 通道号0～6
 * @cnt: buffer数量
 * @返回值: 每片buffer的大小（单位:字节）
 */
int setDataBufferCount(unsigned int chan, unsigned int cnt);

/* @brief: 告知底层取走了一个门铃
 * @chan: 通道号0～6
 * @返回值: 无
 */
void finishTxOnePkg(unsigned int chan);

/* @brief: 获取当前通道的门铃个数
 * @chan: 通道号0～6
 * @返回值: 当前通道的中门铃个数
 */
unsigned int getDbCount(unsigned int chan);

/* @brief: 获取当前通道的门铃值
 * @chan: 通道号0～6
 * @返回值: 当前通道的门铃值
 */
unsigned int getDbVal(unsigned int chan);

/* @brief: 初始化底层Inbound空间
 * @moduleNum: 通道总数
 * @chanId: unsigned char *类型。每个数组元素为通道号的Id
 */
unsigned int initFpgaInbRegs(unsigned int moduleNum, unsigned char *chanId);

/******************************************** 测试demo ****************************************/
unsigned long bufSize[7];

/* 测试接口
 * @dbVal: 门铃值
 * @buf:   拷贝数据的目的地址
 * @bufSize: 每个buffer的大小。单位：字节; 长度4字节对齐
 */
void recvTask(unsigned int dbVal, char *buf, unsigned long bufSize, int cpSize)
{
    /* ddrIndex: ddr内存的编号. 0~6
     * bufIndex: buffer编号.
     * offset:   ddr内存偏移量
     */
    int ddrIndex, bufIndex, offset;  //index:
    unsigned char *rdAddr;

    // 1. 由门铃解析index，获取指定编号的ddr内存首地址
    rdAddr = (unsigned char *)getInbVirtAddr(ddrIndex);

    // 2. 计算偏移地址
    offset = bufIndex * bufSize;

    // 3. 延时建议加上
    usleep(2);

    // 4. 拷贝数据
    memcpy(buf, (unsigned int *)(rdAddr + offset), cpSize);
}

/* 说明：开启指定节点的门铃队列，任务轮询门铃队列，门铃计数不为0则取出门铃寻址inb缓存区，拷贝固定长度16MB报文到buf中
 * 参数：nodeNum: 通道号; int *类型；*nodeNum取值0~6，节点号0～3和6对应解调板，4和5对应采集板
 */
void *dataHandleThread(int *nodeNum)
{
        int i = 0;
        int node = *nodeNum;
        int dbCnt, dbVal;
        int copySize;
        char *buf;

        buf = malloc(sizeof(char) * buf_size);
        if(buf == NULL){
            printf("%s %d ERR:    malloc buf failed\n", __FUNCTION__, __LINE__);
            return NULL;
        }

        // 1. 使能各个节点的门铃队列
        enDataTrans(node, 1);

        // 2. 轮询门铃计数器
        while(1){
                // 2.1 获取门铃计数
                dbCnt = getDbCount(node);

                // 2.2 门铃计数为0, 跳过
                if(!dbCnt){
                        continue;
                }

                // 2.3 轮询到多少门铃，一次处理完
                for(i = 0; i < dbCnt; i++){
                    // 2.4 获取门铃值
                    dbVal = getDbVal(node);

                    // 2.5 解析门铃，从缓存区拷贝指定长度copySize数据到buf中
                    recvTask(dbVal, buf, bufSize[node], copySize);
                    // 2.6
                    finishTxOnePkg(node);
                }
        }

        free(buf);
}

/**************************************************** 初始化流程 ****************************************/
void RIOProcThread::RIOinit(){
    int rioId, lgcId;

    // p2s初始化
    //1. 初始化步骤一，打开p2s设备
    initP2s();
    std::cout << "finish init!" << std::endl;
    // 1. 初始v7
    initV7();

    //2. 初始化步骤二，配置FPGA裸核
    p2s_pcieRequstIdSet(0x300);
    std::cout << "finish p2s_pcieRequstIdSet!" << std::endl;

    int val, link;
    int statusCnt;
    for(int channel = 0;  channel < 8; channel++){
        MAINT_RD_REG(channel, 0x22, val);
        std::cout << channel << " ";
        std::cout << val << std::endl;
        // 判断CPU模块和29模块是否建链, 如果建链再继续初始化，否则结束初始化
        link = ((val >> 8) & 0x3);

        if(link == 3)
        {
            std::cout << "link up" << std::endl;

            initChannel(channel, channel);
            std::cout << "finish initChannel!" << std::endl;
            // 为每个CPU板内部的srio模块分配逻辑ID，并建立lgcId和rioId之间的映射关系
            initRioIdL(channel, channel, 0xe0|channel, 0x0);
            std::cout << "finish initRioIdL!" << std::endl;

            if(channel == 4 || channel == 5)
            {
                for(statusCnt = 4; statusCnt > 0; statusCnt--){
                    /* 如果cpu板和1800通信异常，复位ip核和1800 */
                    if(mr(channel, 0xff, 1, 0x158 + 0x20 * 4, (unsigned int *)&val) == 0){
                        std::cout << "reset cpu srio ip core and 1800!" << std::endl;
                        p2sRioOutputRst(channel);
                        usleep(100 * 1000);
                        rioSwiPortReset(channel, 0xff, 1, 0);
                        rioSwiPortReset(channel, 0xff, 1, 12);
                        rioSwiPortReset(channel, 0xff, 1, 16);
                        usleep(100 * 1000);

                        initChannel(channel, channel);
                        std::cout << "after reset finish initChannel!" << std::endl;
                    }
                }

                initRioIdL(channel, channel, 0xe0|channel, 0x0);
                std::cout << "after reset finish initRioIdL!" << std::endl;

                // 扫链
                rioShowLinkStatus(channel);
                std::cout << "finish rioShowLinkStatus!" << std::endl;
                srioInit(channel);
                std::cout << "finish srioInit!" << std::endl;
            }else{
                // 映射每个解调板内部的v7的rioId和lgcId
                for(int idx = 0; idx < 5; idx++){
                    rioId = (channel << 4 | idx);
                    lgcId = 0x9 + idx;
                    initRioIdL(channel, rioId, lgcId, 0x0);
                }
            }
        }else{
            std::cout << "link down" << std::endl;
        }
    }

    /************************ 新增初始化流程 ********************************/
    unsigned int chanId[7] = {0xff};
    unsigned int bufferCnt;

    for(int i = 0; i < 7; i++){
        chanId[i]  = i;
    }

    initFpgaInbRegs(8, chanId);

    // 例：将通道1的256MB划分16个buffer, 每个buffer大小均为16MB
    int channel = 1;
    bufSize[1] = setDataBufferCount(channel, 16);

    // 例：初始化通道1的底层
    initDataXRegs(channel, 0, 0, 0, 0, 0);

    if(pthread_create(&pid, NULL, dataHandleThread, &channel) != 0){
        printf("ERR:    no.%d pthread create failed\n", i);
        return NULL;
    }

    std::cout << "RIOThread init success!" << std::endl;
    return;
}
