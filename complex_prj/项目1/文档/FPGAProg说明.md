# FPGAProg 库接口文档

## 一、库功能概述

`FPGAProg` 库是 FPGA固件烧录管理库，负责：
- FPGA程序烧写(Flash固化)
- FPGA程序读取(Flash备份)
- FPGA版本信息查询
- 运行配置管理
- 版本热切换

---

## 二、接口函数详细说明

### 2.1 初始化函数

#### ProgFlhGetCfgInit
| 项目 | 说明 |
|------|------|
| **功能** | 初始化FPGA烧录配置 |
| **参数** | `ChannelNum` - 通道数量<br>`pCfg` - 配置参数 |
| **返回值** | BYTE - 状态 |

---

### 2.2 用户操作接口(启动函数)

#### ProFlhStartGetSoftV
| 项目 | 说明 |
|------|------|
| **功能** | 启动获取FPGA软件版本 |
| **参数** | `CANID` - 模块ID(槽位号)<br>`ChipLocation` - 芯片位置(1-载板, 2-扣板) |
| **返回值** | BYTE - 通道索引，0xFF表示失败 |

---

#### ProFlhStartBurn
| 项目 | 说明 |
|------|------|
| **功能** | 启动FPGA固件烧录 |
| **参数** | `CANID` - 模块ID(槽位号)<br>`ChipLocation` - 芯片位置<br>`pConfig` - 烧录配置<br>`DataLen` - 数据长度<br>`pData` - 烧录数据指针 |
| **返回值** | BYTE - 通道索引，0xFF表示失败 |

---

#### ProFlhStartRead
| 项目 | 说明 |
|------|------|
| **功能** | 启动FPGA固件读取 |
| **参数** | `CANID` - 模块ID<br>`ChipLocation` - 芯片位置<br>`FileCode` - 备份码<br>`pData` - 数据缓冲区 |
| **返回值** | BYTE - 通道索引 |

---

#### ProFlhStartGetAllInfo
| 项目 | 说明 |
|------|------|
| **功能** | 启动获取全部软件信息 |
| **参数** | `CANID` - 模块ID<br>`ChipLocation` - 芯片位置 |
| **返回值** | BYTE - 通道索引 |

---

#### ProFlhStartSetConfig
| 项目 | 说明 |
|------|------|
| **功能** | 启动运行配置下发 |
| **参数** | `CANID` - 模块ID<br>`ChipLocation` - 芯片位置<br>`pConfig` - 配置信息 |
| **返回值** | BYTE - 通道索引 |

---

#### ProFlhStartGetConfig
| 项目 | 说明 |
|------|------|
| **功能** | 启动运行配置获取 |
| **参数** | `CANID` - 模块ID<br>`ChipLocation` - 芯片位置 |
| **返回值** | BYTE - 通道索引 |

---

#### ProFlhStartSetSoftVNum
| 项目 | 说明 |
|------|------|
| **功能** | 启动版本号下发 |
| **参数** | `CANID` - 模块ID<br>`ChipLocation` - 芯片位置<br>`pConfig` - 版本配置 |
| **返回值** | BYTE - 通道索引 |

---

#### ProFlhStartChangeVNum
| 项目 | 说明 |
|------|------|
| **功能** | 启动版本热切换 |
| **参数** | `CANID` - 模块ID<br>`ChipLocation` - 芯片位置<br>`pConfig` - 切换配置 |
| **返回值** | BYTE - 通道索引 |

---

### 2.3 核心处理函数

#### ProgFlhMng
| 项目 | 说明 |
|------|------|
| **功能** | FPGA烧录管理主处理函数 |
| **参数** | `index` - 通道索引 |
| **返回值** | void |

**功能：** 根据当前状态机(`bFlhMngSta`)调用对应的处理函数

---

#### ProgFlhMngPro
| 项目 | 说明 |
|------|------|
| **功能** | 固化管理后台处理任务(循环调用) |
| **参数** | 无 |
| **返回值** | void |

---

### 2.4 状态获取函数

#### ProgFlhMngStaGet
| 项目 | 说明 |
|------|------|
| **功能** | 根据CANID获取通道索引 |
| **参数** | `CANID` - 模块ID |
| **返回值** | BYTE - 通道索引，未找到返回0xFF |

---

#### ProgFlhProFGet
| 项目 | 说明 |
|------|------|
| **功能** | 获取烧录操作结果状态 |
| **参数** | `CANID` - 模块ID |
| **返回值** | BYTE - 状态码 |

---

## 三、Progma_Para_Info_Table 数据结构

### 3.1 结构体定义

```c
typedef struct {
    WORD  ModuleID;                   // 模块号/设备ID
    DWORD WriteOffsetADDR;            // 写地址(Flash编程地址)
    DWORD ReadStatusFlagOffsetADDR;   // 读状态地址(查询操作是否完成)
    DWORD ReadFlagClearADDR;          // 读状态清除地址(清除状态标志)
    DWORD ReadOffsetADDR;             // 读地址(Flash读取起始地址)
} Progma_Para_Info;
```

### 3.2 数组定义

```c
static Progma_Para_Info Progma_Para_Info_Table[MODULE_NUM] = {
    //  模块号      写地址         读状态地址      读状态清除地址    读地址
    {1,  0x00110000, 0x00118000, 0x00118000, 0x00110000},
    {2,  0x00110000, 0x00118000, 0x00118000, 0x00110000},
    // ... 共16个元素 (MODULE_NUM=16)
    {16, 0x00110000, 0x00118000, 0x00118000, 0x00110000},
};
```

### 3.3 各字段含义

| 字段 | 含义 | 用途 |
|------|------|------|
| `ModuleID` | 模块/芯片ID | 用于SRIO通信时指定目标设备 |
| `WriteOffsetADDR` | Flash编程地址 | 写入FPGA固件数据的起始地址 |
| `ReadStatusFlagOffsetADDR` | 状态查询地址 | 读取Flash操作状态(忙/完成/错误) |
| `ReadFlagClearADDR` | 状态清除地址 | 写入特定值清除状态标志 |
| `ReadOffsetADDR` | Flash读取地址 | 读取Flash中已固化数据的起始地址 |

### 3.4 地址空间布局

```
FPGA内部地址空间:
┌─────────────────────────────────────────────────────┐
│ 0x00110000 - 0x00117FFF   写数据区 (32KB)          │
│         WriteOffsetADDR → 写入FPGA固件              │
├─────────────────────────────────────────────────────┤
│ 0x00118000 - 0x0011FFFF   状态/控制区 (32KB)       │
│         ReadStatusFlagOffsetADDR → 读取操作状态    │
│         ReadFlagClearADDR → 清除状态标志            │
├─────────────────────────────────────────────────────┤
│ 0x00110000 - 0x0011FFFF   读数据区                 │
│         ReadOffsetADDR → 读取Flash中的固件          │
└─────────────────────────────────────────────────────┘
```

### 3.5 代码中调用位置

#### 3.5.1 初始化配置 (ProgFlhGetCfgInit)

```c
// ProgmaPro.c:316
memcpy(&Progma_Para_Info_Table, pCfg, ChannelNum*sizeof(Progma_Para_Info));
```
- **位置**: `ProgFlhGetCfgInit()` 函数
- **作用**: 将外部配置的参数表复制到数组中，覆盖默认值

#### 3.5.2 根据CanID查找索引

```c
// ProgmaPro.c:143
if(Progma_Para_Info_Table[i].ModuleID == CanID)
```
- **作用**: 遍历数组，通过模块ID找到对应的数组索引

#### 3.5.3 读取操作

```c
// ProgmaPro.c:504 - 读取状态
ProgRead(Progma_Para_Info_Table[index].ModuleID, 
         Progma_Para_Info_Table[index].ReadStatusFlagOffsetADDR, &flag, 1);

// ProgmaPro.c:508 - 清除状态标志
ProgWrite(index, Progma_Para_Info_Table[index].ModuleID,
          Progma_Para_Info_Table[index].ReadFlagClearADDR, &flag, 1);

// ProgmaPro.c:516 - 读取Flash数据
ProgRead(Progma_Para_Info_Table[index].ModuleID,
         Progma_Para_Info_Table[index].ReadOffsetADDR, pdata, 2);
```

#### 3.5.4 写入操作

```c
// ProgmaPro.c:400, 442, 482 - 写入Flash
ProgWrite(index, Progma_Para_Info_Table[index].ModuleID,
          Progma_Para_Info_Table[index].WriteOffsetADDR, (WORD*)temp, wordlen);
```

#### 3.5.5 发送请求

```c
// ProgmaPro.c:1084 - 发送设置配置请求
SendProgSetReq(Progma_Para_Info_Table[index].ModuleID,  
               pFlh_SetConfig_Ctrl->ChipLocation, 
               index, FLH_SET_CONFIG, &pFlh_SetConfig_Ctrl->m_flh_ConfInfo);

// ProgmaPro.c:1140 - 发送版本号设置请求
SendProgSetReq(Progma_Para_Info_Table[index].ModuleID,
               pFlh_SetSoftVNum_Ctrl->ChipLocation,
               index, FLH_SET_VERNUM, &pFlh_SetSoftVNum_Ctrl->m_flh_ConfInfo);
```

---

## 四、烧录流程调用关系详解

### 3.1 整体架构

```
┌─────────────────────────────────────────────────────────────────┐
│                        应用层                                    │
│  用户调用: ProFlhStartBurn()                                   │
└─────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────┐
│                      启动阶段                                    │
│  ProFlhStartBurn()                                             │
│    - 参数校验                                                   │
│    - 初始化状态机: bFlhMngSta = FLH_BURNSTA                     │
│    - 配置数据结构: Flh_Burn_Ctrl                               │
│    - 返回通道索引                                              │
└─────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────┐
│                      处理循环                                    │
│  ProgFlhMngPro()  -- 后台任务循环调用                          │
│    │                                                            │
│    └── ProgFlhMng(index)                                       │
│          │                                                      │
│          ├── ProgDateRecv()    接收数据                          │
│          │                                                      │
│          └── switch(bFlhMngSta) 状态分发                        │
│                  │                                               │
│                  └── case FLH_BURNSTA:                         │
│                          ProFlhBurn() 烧录处理                  │
└─────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────┐
│                      通信层                                      │
│  ProgSendBurnData() → FPGA/通信驱动                            │
└─────────────────────────────────────────────────────────────────┘
```

### 3.2 ProFlhStartBurn 详解

```c
BYTE ProFlhStartBurn(WORD CANID, BYTE ChipLocation, BYTE* pConfig, DWORD DataLen, BYTE* pData)
{
    // 1. 获取通道索引
    index = ProgFlhMngStaGet(CANID);
    
    // 2. 参数校验
    if(index==0xff || DataLen==0 || pData==NULL || pConfig==NULL || DataLen>MAX_FILE_LEN)
        return 0xff;
    
    // 3. 设置状态机为烧录状态
    sFLASHMNG_CTRL[index].bFlhMngSta = FLH_BURNSTA;      // 烧录中
    sFLASHMNG_CTRL[index].bFlhProF = FLH_WORKING;         // 工作中
    
    // 4. 清空烧录控制结构
    memset(&sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl, 0, sizeof(...));
    
    // 5. 设置标志: 可以开始发送
    sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.FLAG = 1;
    
    // 6. 配置烧录参数
    sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.SlotID = CANID;         // 槽位号
    sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.DataLen = DataLen;      // 数据长度
    
    // 7. 计算总包数 (每包1024字节)
    pktsum = (DataLen % PKT_DATA_LEN == 0) 
             ? (DataLen / PKT_DATA_LEN) 
             : (DataLen / PKT_DATA_LEN + 1);
    
    // 8. 保存数据指针
    sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.pData = pData;
    
    // 9. 复制烧录配置
    memcpy(&sFLASHMNG_CTRL[index].sFlh_Burn_Ctrl.m_BurnConfig, 
           pConfig, sizeof(BurnConfig));
    
    // 10. 返回通道索引
    return index;
}
```

**BurnConfig 结构体:**
```c
typedef struct {
    BYTE LoadModule;        // 1=Flash空间, 2=直通加载
    BYTE ChipLocation;     // 1=载板, 2=扣板
    WORD LoadFileSeq;      // 文件序列号
    WORD LoadDataSeq;      // 数据包序号
    BYTE VesionInfo[44];   // 版本信息
} BurnConfig;
```

---

### 3.3 ProgFlhMng 详解

```c
void ProgFlhMng(BYTE index)
{
    // 1. 接收数据处理
    ProgDateRecv(index);
    
    // 2. 根据状态机执行对应操作
    switch(pFlhmsg->bFlhMngSta)
    {
        case FLH_IDLESTA:           // 空闲状态
            break;
            
        case FLH_GETSOFTVSTA:       // 获取版本
            Flag = ProFlhGetSoftV(index, &pFlhmsg->sFlh_SoftV_Ctrl, &pFlhmsg->bFlhProF);
            if(Flag==0 || Flag==0x55)
                pFlhmsg->bFlhMngSta = FLH_IDLESTA;
            break;
            
        case FLH_BURNSTA:           // ★烧录状态★
            Flag = ProFlhBurn(index, &pFlhmsg->sFlh_Burn_Ctrl, &pFlhmsg->bFlhProF);
            if(Flag==0 || Flag==0x55)
                pFlhmsg->bFlhMngSta = FLH_IDLESTA;
            break;
            
        case FLH_READSTA:           // 读取状态
            Flag = ProFlhRead(index, &pFlhmsg->sFlh_Read_Ctrl, &pFlhmsg->bFlhProF);
            ...
            
        case FLH_GETINFOSTA:        // 获取全部信息
        case FLH_SETCFGSTA:         // 设置配置
        case FLH_GETCFGSTA:         // 获取配置
        case FLH_SETVNUMSTA:        // 设置版本号
        case FLH_CHGEVSTA:          // 版本切换
            ...
    }
    
    // 3. 超时处理
    if(pFlhmsg->bFlhOverF == 1) {
        pFlhmsg->wTimeOverCnt++;
        if(pFlhmsg->wTimeOverCnt >= FLH_MAXTIMEOVER) {  // 超时阈值
            pFlhmsg->bFlhOverF = 0;
            pFlhmsg->bFlhMngSta = FLH_IDLESTA;
            pFlhmsg->bFlhProF = FLH_OVERTIME;            // 超时错误
        }
    }
}
```

---

### 3.4 ProFlhBurn 详解(核心烧录逻辑)

```c
BYTE ProFlhBurn(BYTE index, Flh_Burn_Ctrl* pFlh_Burn_Ctrl, BYTE* ProgF)
{
    // 1. 参数校验
    if(pFlh_Burn_Ctrl == NULL || ProgF == NULL)
        return 0xff;
    
    // 2. 判断是否收到回复
    if(pFlh_Burn_Ctrl->FLAG)
    {
        // === 收到回复 ===
        
        if(pFlh_Burn_Ctrl->FLAG == 1)
        {
            // 2.1 检查是否全部发送完成
            if(pFlh_Burn_Ctrl->SendLen >= pFlh_Burn_Ctrl->DataLen)
            {
                // 烧录完成
                *ProgF = FLH_OK;
                return 0;
            }
            
            // 2.2 计算本次发送长度
            if(pFlh_Burn_Ctrl->SendLen + PKT_DATA_LEN <= pFlh_Burn_Ctrl->DataLen)
                pFlh_Burn_Ctrl->CurSendLen = PKT_DATA_LEN;  // 1024字节
            else
                pFlh_Burn_Ctrl->CurSendLen = pFlh_Burn_Ctrl->DataLen - pFlh_Burn_Ctrl->SendLen;
            
            // 2.3 包序号递增
            pFlh_Burn_Ctrl->m_BurnConfig.LoadDataSeq++;
            
            // 2.4 构造发送数据结构
            BinFile_Send_REQ *ptemp = &g_ProgSendData[index][...];
            
            // 2.5 填充数据包
            ptemp->subMode[1] = FLH_BURNDATA;      // 命令码
            ptemp->ModuleID = ModuleID;             // 模块ID
            memcpy(&ptemp->m_BurnConfig, ...);      // 烧录配置
            ptemp->DataLen[0/1] = ...;              // 数据长度
            memcpy(ptemp->Data, pData, ...);         // 复制数据
            ptemp->DataCRC = GetCrc16(...);         // CRC校验
            
            // 2.6 大小端转换(如需要)
            WORD2MSB(ptemp->Data, PKT_DATA_LEN/2);
            
            // 2.7 设置标志为等待回复
            pFlh_Burn_Ctrl->FLAG = 0;
            
            // 2.8 发送数据
            ProgSendBurnData(index, FLH_BURNDATA, (BYTE*)ptemp, sizeof(...)+PKT_DATA_LEN);
        }
        else
        {
            // === 错误处理 ===
            switch(pFlh_Burn_Ctrl->FLAG)
            {
                case 3: *ProgF = FLH_BURNRECVERR;   break;  // 接收失败
                case 4: *ProgF = FLH_BURNFILESEQERR; break; // 文件序号错误
                case 5: *ProgF = FLH_BURNRECVERR;   break; // 序列号错误
                default: *ProgF = FLH_OTHERERR;      break; // 其他错误
            }
            return 0x55;  // 结束标志
        }
    }
    
    return 0xff;  // 继续等待
}
```

---

### 3.5 烧录数据流程图

```
┌──────────────────────────────────────────────────────────────────┐
│                      用户调用                                     │
│   ProFlhStartBurn(CANID, ChipLocation, pConfig, DataLen, pData) │
└──────────────────────────────────────────────────────────────────┘
                                │
                                ▼
┌──────────────────────────────────────────────────────────────────┐
│  ① 初始化                                                        │
│  - 设置状态: bFlhMngSta = FLH_BURNSTA                            │
│  - 计算总包数: pktsum = DataLen / 1024 + 1                       │
│  - 设置标志: FLAG = 1 (可发送)                                   │
└──────────────────────────────────────────────────────────────────┘
                                │
                                ▼
┌──────────────────────────────────────────────────────────────────┐
│  ② 后台循环: ProgFlhMng()                                        │
│  - 调用 ProFlhBurn()                                            │
└──────────────────────────────────────────────────────────────────┘
                                │
                                ▼
┌──────────────────────────────────────────────────────────────────┐
│  ③ ProFlhBurn() 处理                                            │
│                                                                  │
│  判断 FLAG == 1 (可发送):                                        │
│     │                                                            │
│     ├── 发送完成?                                                │
│     │   └── SendLen >= DataLen → 返回 FLH_OK                   │
│     │                                                            │
│     └── 发送下一包:                                              │
│         ├── 计算本次长度: CurSendLen                             │
│         ├── 包序号++: LoadDataSeq++                             │
│         ├── 构造数据包: BinFile_Send_REQ                        │
│         │       ├── 命令码: FLH_BURNDATA (0x0304)              │
│         │       ├── 模块ID: ModuleID                           │
│         │       ├── 配置: BurnConfig                           │
│         │       ├── 数据: Data[1024]                           │
│         │       └── CRC: DataCRC                               │
│         ├── CRC校验: GetCrc16()                                │
│         ├── 设置FLAG=0 (等待回复)                               │
│         └── 发送: ProgSendBurnData()                           │
│                                                                  │
│  判断 FLAG == 0 (等待中):                                       │
│     └── 返回 0xff，继续循环                                      │
└──────────────────────────────────────────────────────────────────┘
                                │
                                ▼
┌──────────────────────────────────────────────────────────────────┐
│  ④ 数据发送 ProgSendBurnData()                                  │
│  - 组帧: 添加协议头(起始码、长度、源/目的地址等)                  │
│  - 校验和: 计算CRC16                                             │
│  - 发送: 通过EMIF/PCIe发送到FPGA                                │
└──────────────────────────────────────────────────────────────────┘
                                │
                                ▼
┌──────────────────────────────────────────────────────────────────┐
│  ⑤ 等待FPGA回复 ProgDateRecv()                                   │
│  - 接收: FPGA响应数据包                                          │
│  - 校验: CRC校验                                                 │
│  - 更新: SendLen += CurSendLen                                   │
│  - 设置: FLAG = 1 (收到回复，可以继续发送)                       │
└──────────────────────────────────────────────────────────────────┘
                                │
                                ▼
┌──────────────────────────────────────────────────────────────────┐
│  ⑥ 循环直到完成                                                  │
│  - 重复步骤②-⑤，直到全部数据发送完成                              │
│  - 超时检测: FLH_MAXTIMEOVER                                    │
└──────────────────────────────────────────────────────────────────┘
```

---

### 3.6 关键数据结构

#### FLASHMNG_CTRL (烧录控制结构)

```c
typedef struct {
    BYTE bFlhMngSta;           // 状态机
    BYTE bFlhProF;             // 操作结果
    DWORD wTimeOverCnt;        // 超时计数
    BYTE bFlhOverF;            // 超时标志
    
    Flh_SoftV_Ctrl sFlh_SoftV_Ctrl;      // 版本查询
    Flh_Burn_Ctrl sFlh_Burn_Ctrl;         // ★烧录控制
    Flh_Read_Ctrl sFlh_Read_Ctrl;         // 读取控制
    Flh_GetInfo_Ctrl sFlh_GetInfo_Ctrl;   // 信息查询
    Flh_SetConfig_Ctrl sFlh_SetConfig_Ctrl; // 配置设置
    Flh_GetConfig_Ctrl sFlh_GetConfig_Ctrl; // 配置获取
    Flh_SetSoftVNum_Ctrl sFlh_SetSoftVNum_Ctrl; // 版本号设置
    Flh_ChangeV_Ctrl sFlh_ChangeV_Ctrl;   // 版本切换
} FLASHMNG_CTRL;
```

#### Flh_Burn_Ctrl (烧录控制)

```c
typedef struct {
    BYTE FLAG;                  // 0-等待回复, 1-收到回复, 2-超时, 3/4/5-错误
    BYTE SlotID;                // 槽位号
    BYTE BurnMod;              // 固化模式
    BurnConfig m_BurnConfig;   // 烧录配置
    DWORD DataLen;             // 数据总长度
    DWORD SendLen;             // 已发送长度
    WORD pktsum;               // 总包数
    WORD CurSendLen;           // 当前包长度
    BYTE* pData;               // 数据指针
} Flh_Burn_Ctrl;
```

---

### 3.7 状态码定义

```c
// 操作状态
FLH_WORKING = 0       // 操作进行中
FLH_OVERTIME = 1      // 操作超时
FLH_OK = 9            // 操作成功

// 烧录错误码
FLH_BURNFILESEQERR    // 固化数据文件序号错误
FLH_BURNRECVERR       // 固化数据接收失败
FLH_BURNSEQERR        // 固化数据报文序列号错误

// 状态机
FLH_IDLESTA = 0       // 空闲
FLH_GETSOFTVSTA       // 获取版本
FLH_BURNSTA           // ★烧录中
FLH_READSTA           // 读取中
FLH_GETINFOSTA        // 获取信息
FLH_SETCFGSTA         // 设置配置
FLH_GETCFGSTA         // 获取配置
FLH_SETVNUMSTA        // 设置版本号
FLH_CHGEVSTA          // 版本切换
```

---

## 四、完整烧录时序图

```
用户程序                  FPGAProg库                  FPGA硬件
   │                         │                          │
   │ ProFlhStartBurn()      │                          │
   │───────────────────────>│                          │
   │  初始化控制结构        │                          │
   │  返回通道索引          │                          │
   │<───────────────────────│                          │
   │                         │                          │
   │  (循环调用)            │                          │
   │  ProgFlhMng()          │                          │
   │───────────────────────>│                          │
   │                         │                          │
   │                    ProFlhBurn()                  │
   │                    ─────────────────>  发送第一包  │
   │                    <─────────────────  ACK回复    │
   │                         │                          │
   │                         │ (FLAG=1, 继续发送)      │
   │                    ─────────────────>  发送第二包  │
   │                    <─────────────────  ACK回复    │
   │                         │                          │
   │                         :                          :
   │                         :                          :
   │                    ─────────────────>  发送第N包  │
   │                    <─────────────────  ACK回复    │
   │                         │                          │
   │                    返回 FLH_OK                     │
   │<───────────────────────│                          │
   │                         │                          │
   │  (烧录完成)            │                          │
```
