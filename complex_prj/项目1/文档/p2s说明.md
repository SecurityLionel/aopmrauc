# P2S 库接口文档

## 一、库功能概述

`p2s` 库是 PCIe to SRIO 桥接库，实现以下功能：
- PCIe 设备驱动接口
- SRIO (Serial RapidIO) 协议通信
- 数据传输管理
- 交换机配置与管理
- 门铃(Doorbell)中断处理

---

## 二、接口函数详细说明

### 2.1 基础接口函数

#### initP2s
| 项目 | 说明 |
|------|------|
| **功能** | 初始化P2S设备，打开驱动，创建内存映射 |
| **参数** | 无 |
| **返回值** | unsigned int - 文件描述符，失败返回-1 |

**初始化操作：**
1. 打开 `/dev/pcie2srio_driver` 设备
2. 打开 `/dev/mem` 用于内存映射
3. 初始化5个信号量(读写、维护、门铃)
4. 内存映射FPGA地址空间(16MB)

---

#### initChannel
| 项目 | 说明 |
|------|------|
| **功能** | 初始化指定SRIO通道 |
| **参数** | `channel` - 通道号(0-7)<br>`id` - 设备ID |
| **返回值** | void |

**操作：** 通过SRIO内存写配置通道参数

---

#### destroyFd
| 项目 | 说明 |
|------|------|
| **功能** | 关闭设备文件描述符 |
| **参数** | 无 |
| **返回值** | void |

---

#### getInbAddr / getInbVirtAddr
| 项目 | 说明 |
|------|------|
| **功能** | 获取入端口(Inbound)地址 |
| **参数** | `index` - 入端口索引(0-31) |
| **返回值** | getInbAddr: unsigned int (物理地址)<br>getInbVirtAddr: long (虚拟地址) |

---

#### pcieRdReg / pcieWrReg
| 项目 | 说明 |
|------|------|
| **功能** | 读写PCIE寄存器 |
| **参数** | `offset` - 寄存器偏移地址<br>`val` - 写入值(写操作) |
| **返回值** | pcieRdReg: unsigned int (读取值)<br>pcieWrReg: void |

**实现：** 直接通过内存映射读写FPGA寄存器

---

### 2.2 SRIO入端口管理

#### p2sRioInboundInit
| 项目 | 说明 |
|------|------|
| **功能** | 初始化指定入端口 |
| **参数** | `index` - 入端口索引 |
| **返回值** | int - OK/ERROR |

**操作：** 配置入端口的物理地址寄存器

---

#### mapInb2Srio
| 项目 | 说明 |
|------|------|
| **功能** | 映射入端口到SRIO设备 |
| **参数** | `index` - 入端口索引<br>`modouleId` - 模块ID |
| **返回值** | int - OK/ERROR |

---

#### initFpgaInbRegs
| 项目 | 说明 |
|------|------|
| **功能** | 初始化多个FPGA入端口寄存器 |
| **参数** | `moduleNum` - 模块数量<br>`chanId` - 模块ID数组 |
| **返回值** | unsigned int - 状态 |

**操作流程：**
```
for each module:
    1. getInbAddr(index)     获取入端口物理地址
    2. checkFpgaInbInval()   检查入端口是否有效
    3. p2sRioInboundInit()   初始化入端口
    4. mapInb2Srio()         映射到SRIO
```

---

### 2.3 SRIO数据传输

#### mw (内存写)
| 项目 | 说明 |
|------|------|
| **功能** | SRIO内存写操作 |
| **参数** | `channel` - 通道号<br>`destId` - 目标设备ID<br>`hop` - 跳数<br>`offset` - 目标偏移地址<br>`val` - 写入值 |
| **返回值** | int - OK/ERROR |

#### mr (内存读)
| 项目 | 说明 |
|------|------|
| **功能** | SRIO内存读操作 |
| **参数** | `channel` - 通道号<br>`destId` - 目标设备ID<br>`hop` - 跳数<br>`offset` - 目标偏移地址<br>`pVal` - 读取值输出 |
| **返回值** | int - OK/ERROR |

---

#### Vx7_0_RioWriteDataL
| 项目 | 说明 |
|------|------|
| **功能** | SRIO写数据(带地址转换) |
| **参数** | `srcId` - 源ID<br>`logicId` - 逻辑ID<br>`offset` - 偏移地址<br>`pData` - 数据指针<br>`size` - 数据大小 |
| **返回值** | int - OK/ERROR |

**操作流程：**
```
1. getRioidL()  逻辑ID转物理ID
2. 地址对齐处理
3. memcpy()    复制数据到 outbound 缓冲区
4. p2sRioWrite() 执行SRIO NWRITE操作
```

---

#### Vx7_0_RioReadDataL
| 项目 | 说明 |
|------|------|
| **功能** | SRIO读数据(带地址转换) |
| **参数** | `srcId` - 源ID<br>`logicId` - 逻辑ID<br>`offset` - 偏移地址<br>`pBuf` - 缓冲区指针<br>`size` - 读取大小 |
| **返回值** | int - OK/ERROR |

---

### 2.4 门铃操作

#### waitDoorBell
| 项目 | 说明 |
|------|------|
| **功能** | 等待门铃中断 |
| **参数** | 无 |
| **返回值** | unsigned int - 门铃值 |

#### RioSendDoorbellL
| 项目 | 说明 |
|------|------|
| **功能** | 发送门铃 |
| **参数** | `channel` - 通道号<br>`logicId` - 逻辑ID<br>`data` - 门铃数据 |
| **返回值** | int - OK/ERROR |

---

### 2.5 交换机API

#### rioCheckLocalPort
| 项目 | 说明 |
|------|------|
| **功能** | 检查本地端口是否正常 |
| **参数** | `channel` - 通道号 |
| **返回值** | int - 状态码 |

---

#### rioSwiSetRoute_D
| 项目 | 说明 |
|------|------|
| **功能** | 设置全局路由表 |
| **参数** | `channel` - 通道号<br>`swId` - 交换机ID<br>`hop` - 跳数<br>`rioid` - RIO设备ID<br>`routePort` - 路由端口 |
| **返回值** | int - OK/ERROR |

---

#### rioSwiPortEnable
| 项目 | 说明 |
|------|------|
| **功能** | 使能交换机端口 |
| **参数** | `channel` - 通道号<br>`rioid` - RIO设备ID<br>`hop` - 跳数<br>`port` - 端口号 |
| **返回值** | int - OK/ERROR |

---

#### rioSwiPortStatus
| 项目 | 说明 |
|------|------|
| **功能** | 获取交换机端口状态 |
| **参数** | `channel` - 通道号<br>`rioId` - RIO设备ID<br>`hop` - 跳数<br>`port` - 端口号<br>`pri` - 优先级<br>`r158` - 输出状态 |
| **返回值** | 1-link-down, 2-link-ok, 3-link-err, -1-失败 |

---

#### rioSwiPortReset
| 项目 | 说明 |
|------|------|
| **功能** | 复位交换机端口 |
| **参数** | `channel` - 通道号<br>`swiId` - 交换机ID<br>`hop` - 跳数<br>`port` - 端口号 |
| **返回值** | int - OK/ERROR |

---

#### rioScan
| 项目 | 说明 |
|------|------|
| **功能** | SRIO扫链，发现所有连接设备 |
| **参数** | `channel` - 通道号 |
| **返回值** | int - 设备数量 |

---

#### runSrioLinkTsk
| 项目 | 说明 |
|------|------|
| **功能** | 运行SRIO链路监控任务 |
| **参数** | `channel` - 通道号 |
| **返回值** | int - 状态 |

---

### 2.6 设备初始化

#### boardInitialize
| 项目 | 说明 |
|------|------|
| **功能** | 板级初始化，整合所有初始化操作 |
| **参数** | `mode` - 模式(0-正常模式, 1-测试模式)<br>`cjBufCnt` - 采集板缓冲区数量<br>`jtBufCnt` - 解调板缓冲区数量<br>`flag` - 是否初始化入端口 |
| **返回值** | void |

---

## 三、RioInitialize 调用关系详解

### 3.1 函数原型

```c
int RioInitialize(void);
```

### 3.2 完整调用流程

```
RioInitialize()
    │
    ├── 1. 打开P2S设备并获取出端口地址
    │       │
    │       ├── initP2s()
    │       │       │
    │       │       ├── open("/dev/pcie2srio_driver", O_RDWR)  // 打开P2S驱动设备
    │       │       ├── open("/dev/mem", O_RDWR)               // 打开内存设备用于映射
    │       │       │
    │       │       ├── sem_init(&rioNRd_sem_mutex, 0, 1)      // 初始化读互斥信号量
    │       │       ├── sem_init(&rioNWr_sem_mutex, 0, 1)     // 初始化写互斥信号量
    │       │       ├── sem_init(&rio_rdwr_sem, 0, 1)          // 初始化读写信号量
    │       │       ├── sem_init(&rio_Maint_sem, 0, 1)        // 初始化维护信号量
    │       │       └── mmap(16MB)                              // 映射FPGA地址空间到用户态
    │       │
    │       └── getoutbAddr()   // 获取出端口物理地址
    │
    ├── 2. 初始化V7设备
    │       initV7()            // 初始化V7处理板
    │
    ├── 3. 配置FPGA请求ID
    │       │
    │       └── p2s_pcieRequstIdSet(0x300)
    │               │
    │               └── P2S_WR_REG(PCIe_REQUESTER_ID, 0x300)  // 设置PCIe请求者ID
    │
    ├── 4. 遍历8个SRIO通道进行初始化
    │       for(channel = 0; channel < 8; channel++)
    │       │
    │       ├── 4.1 initChannel(channel, channel)
    │       │       │
    │       │       └── mw(channel, 0xff, 0, 0x60, (id << 16 | id))
    │       │               │      │  │  │     │
    │       │               │      │  │  │     └── 写入值: (id<<16 | id)
    │       │               │      │  │  └────── 偏移地址0x60 (通道配置寄存器)
    │       │               │      │  └───────── hop=0 (直连)
    │       │               │      └──────────── destId=0xff (广播)
    │       │               └──────────────────── channel
    │       │               │
    │       │               └── 调用 p2sRioMwr() 通过SRIO维护接口写入
    │       │
    │       ├── 4.2 读取链路状态
    │       │       │
    │       │       └── MAINT_RD_REG(channel, 0x22, &val)
    │       │               │
    │       │               └── 读取0x22端口状态寄存器，判断bit[8:9]
    │       │                   - link = (val >> 8) & 0x3
    │       │                   - link == 3 表示链路正常
    │       │
    │       └── 4.3 如果链路正常(link == 3)，执行:
    │               │
    │               ├── 4.3.1 initRioIdL(channel, channel, 0xe0|channel, 0x0)
    │               │       │
    │               │       └── 建立ID映射表:
    │               │           idR2L[rioid] = lgcid    // RIO ID -> Logic ID
    │               │           idL2R[lgcid] = rioid    // Logic ID -> RIO ID
    │               │           idR2P[rioid] = phyid    // RIO ID -> 物理ID
    │               │
    │               ├── 4.3.2 特殊处理(channel == 4 || channel == 5 采集板):
    │               │       │
    │               │       ├── 4.3.2.1 链路检测与复位
    │               │       │       │
    │               │       │       ├── mr(channel, 0xff, 1, 0x158+0x20*4, &val)
    │               │       │       │       // 读取CPU板1800端口状态
    │               │       │       │
    │               │       │       └── 如果异常则:
    │               │       │           ├── p2sRioOutputRst(channel)  // 复位SRIO输出
    │               │       │           ├── rioSwiPortReset(0xff, 1, 0)     // 复位端口0
    │               │       │           ├── rioSwiPortReset(0xff, 1, 12)    // 复位端口12
    │               │       │           └── rioSwiPortReset(0xff, 1, 16)    // 复位端口16
    │               │       │
    │               │       ├── 4.3.2.2 端口状态检查与修复
    │               │       │       │
    │               │       │       └── for(port=0; port<18; port++)
    │               │       │           └── 如果端口异常则:
    │               │       │               ├── mw(0xffffffff)  // 写端口清除错误
    │               │       │               └── rioSwiPortReset()  // 复位端口
    │               │       │
    │               │       ├── 4.3.2.3 重新初始化ID映射
    │               │       │       initRioIdL(channel, channel, 0xe0|channel, 0x0)
    │               │       │
    │               │       ├── 4.3.2.4 扫链显示状态
    │               │       │       rioShowLinkStatus(channel)  // 显示链路状态
    │               │       │
    │               │       └── 4.3.2.5 SRIO初始化
    │               │               srioInit(channel)  // 初始化SRIO IP核
    │               │
    │               └── 4.3.3 其他通道(channel != 4 && channel != 5 解调板):
    │                       │
    │                       └── for(idx = 0; idx < 5; idx++)
    │                               rioId = (channel << 4 | idx)
    │                               lgcId = 0x9 + idx
    │                               initRioIdL(channel, rioId, lgcId, 0x0)
    │                               // 为每个解调板内的5个V7芯片建立ID映射
    │
    └── 5. 返回成功
            return 0
```

### 3.3 每一步操作详细说明

#### 步骤1: initP2s() - P2S设备初始化

| 序号 | 操作 | 说明 |
|------|------|------|
| 1.1 | `open("/dev/pcie2srio_driver")` | 打开字符设备，获取文件描述符用于后续操作 |
| 1.2 | `open("/dev/mem")` | 打开内存设备，为内存映射做准备 |
| 1.3 | `sem_init()` x5 | 初始化5个信号量:<br>- `rioNRd_sem_mutex`: 读操作互斥<br>- `rioNWr_sem_mutex`: 写操作互斥<br>- `rio_rdwr_sem`: 读写同步<br>- `rio_Maint_sem`: SRIO维护操作同步<br>- `rio_db_sem`: 门铃操作同步 |
| 1.4 | `mmap(16MB)` | 将FPGA的16MB地址空间映射到用户态，实现零拷贝访问 |

#### 步骤2: initV7() - V7设备初始化

初始化V7处理板相关资源。

#### 步骤3: p2s_pcieRequstIdSet(0x300) - 配置请求ID

向PCIe请求者ID寄存器写入0x300，用于标识本地设备。

#### 步骤4: 通道遍历初始化

遍历0-7共8个通道:
- **通道0-3**: 解调板(每板4片V7 = 4个逻辑ID: 0x9-0xd)
- **通道4-5**: 采集板(1800通信 + SRIO初始化)
- **通道6-7**: 未使用或预留

##### 4.1 initChannel() - 通道配置

```c
mw(channel, 0xff, 0, 0x60, (id << 16 | id))
```
- 目的: 配置通道的设备ID
- 原理: 通过SRIO内存写(MRMW/MWR)操作向0x60偏移地址写入ID值

##### 4.2 链路检测

读取端口状态寄存器0x22，判断bit[8:9]:
- `link == 0`: 无连接
- `link == 1`: 仅有请求
- `link == 2`: 仅有确认
- `link == 3`: 链路已建立(正常)

##### 4.3 ID映射表初始化 initRioIdL()

建立三层映射关系:
- `idR2L[rioid] = lgcid`: RIO物理ID → 逻辑ID
- `idL2R[lgcid] = rioid`: 逻辑ID → RIO物理ID
- `idR2P[rioid] = phyid`: RIO物理ID → 物理ID

##### 4.4 采集板特殊处理(channel 4/5)

1. **链路异常检测**: 读取0x158+0x20*4(1800端口)状态
2. **异常复位**: 
   - 复位SRIO输出模块
   - 复位交换机端口0/12/16
3. **端口修复**: 遍历18个端口，清除错误状态
4. **扫链**: `rioShowLinkStatus()` 显示各设备连接状态
5. **SRIO初始化**: `srioInit()` 初始化SRIO IP核

##### 4.5 解调板处理(channel 0-3)

为每块解调板内的5个V7芯片建立映射:
- `rioId = (channel << 4 | idx)`  // 0x00-0x0F, 0x10-0x1F...
- `lgcId = 0x9 + idx`             // 逻辑ID: 0x9-0xd

### 3.4 关键数据结构

#### ID映射表

```c
struct rioidMap_s {
    unsigned short idR2L[0x100];   // RIO ID(0-255) -> Logic ID(0-1023)
    unsigned short idL2R[0x400];  // Logic ID -> RIO ID
    unsigned short idR2P[0x100]; // RIO ID -> 物理ID
} rioidMap[8];  // 每个通道独立
```

#### SRIO地址参数含义

| 参数 | 含义 |
|------|------|
| `channel` | SRIO通道号(0-7) |
| `destId` | 目标设备ID |
| `hop` | 跳数(0=直连, 1=经过1个交换机) |
| `offset` | 目标设备内部寄存器偏移 |

### 3.5 设备连接关系

```
CPU (PCIe host)
    │
    ├── Channel 0 ── Switch ── 解调板0 (4片V7: ID 0x9-0xd)
    ├── Channel 1 ── Switch ── 解调板1 (4片V7)
    ├── Channel 2 ── Switch ── 解调板2 (4片V7)
    ├── Channel 3 ── Switch ── 解调板3 (4片V7)
    │
    ├── Channel 4 ── Switch ── 采集板0 (1800交换芯片)
    │                    └── CPU模块
    │
    └── Channel 5 ── Switch ── 采集板1 (1800交换芯片)
                         └── CPU模块
```

---

## 四、srioInit 接口详解

### 4.1 函数原型

```c
void srioInit(unsigned short channel);
```

### 4.2 调用位置

`srioInit` 在 `RioInitialize` 中被调用，仅针对 **采集板通道 (channel 4/5)**：

```c
// usrApi.c:261
if (channel == 4 || channel == 5) {
    // ...
    srioInit(channel);  // 初始化SRIO
}
```

### 4.3 完整调用流程

```
srioInit(channel)
    │
    ├── 1. 检查本地端口状态
    │       │
    │       └── rioCheckLocalPort(channel)
    │               │
    │               ├── rioHostDevSet(channel)
    │               │       │
    │               │       └── mr(channel, 0xFF, 0, 0x0, &did)
    │               │               │      │   │  │
    │               │               │      │   │  └─── 读取设备ID
    │               │               │      │   └──────── hop=0 (直连)
    │               │               │      └───────────── destId=0xFF (广播)
    │               │               └───────────────────── channel
    │               │
    │               └── getLocalPortStatus(channel)
    │                       │
    │                       └── mr(channel, 0xFF, 0, RIO_SWITCH_ERR_STAT_CSR(0), &regv)
    │                               │
    │                               └── 读取端口0的错误状态寄存器
    │                                       - bit[0]=1: No-link
    │                                       - bit[1]=1: link-OK
    │                                       - bit[8,14]=1: 端口错误停止
    │
    │       循环6次检测，每次间隔200ms
    │       返回: OK=成功, ERROR=失败
    │
    ├── 2. SRIO扫链
    │       │
    │       └── rioScan(channel)
    │               │
    │               ├── 2.1 初始化信号量
    │               │       sem_init(&port_stat_sem, 0, 1)
    │               │
    │               ├── 2.2 使能端口4并设置路由
    │               │       │
    │               │       ├── rioSwiPortEnable(channel, 0xff, 1, 4)
    │               │       │       │
    │               │       │       ├── 读取端口控制寄存器1
    │               │       │       ├── 清除lockout位
    │               │       │       └── 设置TX/RX使能
    │               │       │
    │               │       └── rioSwiSetRoute_D(channel, 0xff, 1, channel, 4)
    │               │               │
    │               │               └── 写入路由表: RIOID -> port4
    │               │
    │               ├── 2.3 遍历18个端口进行探测
    │               │       for(i = 0; i < PORTS_CNT; i++)  // PORTS_CNT=18
    │               │       │
    │               │       ├── 2.3.1 初始化端口信息
    │               │       │       port[i].portNo = swiPort[i]
    │               │       │       port[i].logicStatus = SW_PORT_LINK_DEF
    │               │       │
    │               │       ├── 2.3.2 使能端口
    │               │       │       rioSwiPortEnable(channel, 0xff, 1, port[i])
    │               │       │
    │               │       ├── 2.3.3 探测端口状态
    │               │       │       │
    │               │       │       └── rioPortIsActive(channel, &port[i])
    │               │       │               │
    │               │       │               └── rioSwiPortStatus()
    │               │       │                       │
    │               │       │                       └── 读取错误状态寄存器
    │               │       │                               返回:
    │               │       │                               - 1: link-down
    │               │       │                               - 2: link-ok
    │               │       │                               - 3: link-err (需恢复)
    │               │       │
    │               │       └── 2.3.4 如果端口link-up:
    │               │               │
    │               │               ├── 设置设备基础ID
    │               │               │       rioSetBaseDevId()
    │               │               │
    │               │               ├── 添加RIOID路由
    │               │               │       rioSwiSetRoute_D(channel, 0xff, 1, rioid, portNo)
    │               │               │
    │               │               ├── 配置发现
    │               │               │       rioSetRioIdLockReg()
    │               │               │       rioSetDiscv()
    │               │               │
    │               │               ├── 读取设备信息
    │               │               │       rioGetDevPhyId()  // 物理ID
    │               │               │       rioGetDevLgcId()  // 逻辑ID
    │               │               │
    │               │               ├── 建立ID映射表
    │               │               │       rioidMap[channel].idR2L[rioid] = lgcid
    │               │               │       rioidMap[channel].idL2R[lgcid] = rioid
    │               │               │       rioidMap[channel].idR2P[rioid] = phyid
    │               │               │
    │               │               └── 添加逻辑ID路由
    │               │                       rioSwiSetRoute_D(channel, 0xff, 1, lgcid, portNo)
    │               │
    │               └── 2.4 打印扫链结果
    │                       遍历所有端口，打印连接状态
    │
    └── 3. 返回
```

### 4.4 每一步操作详细说明

#### 4.4.1 rioCheckLocalPort() - 本地端口检查

| 步骤 | 操作 | 说明 |
|------|------|------|
| 1 | `rioHostDevSet(channel)` | 读取本地设备ID，确认SRIO IP核正常工作 |
| 2 | `getLocalPortStatus(channel)` | 读取端口0的错误状态寄存器:<br>- `regv & 0x01`: No-link检测<br>- `regv & 0x02`: Link-OK检测<br>- `regv & 0x00010104`: 错误停止状态 |
| 3 | 循环6次 | 每次间隔200ms，超时返回ERROR |

**返回值:**
- `OK (1)`: 端口正常
- `ERROR (-1)`: 端口异常

#### 4.4.2 rioScan() - SRIO扫链

| 步骤 | 操作 | 说明 |
|------|------|------|
| 1 | 初始化信号量 | 创建 `port_stat_sem` 用于端口状态同步 |
| 2 | 使能端口4 | 端口4连接CPU模块 |
| 3 | 设置CPU模块路由 | `rioSwiSetRoute_D(channel, 0xff, 1, channel, 4)` |
| 4 | 遍历18个端口 | 探测每个端口的连接状态 |
| 5 | 端口激活检测 | `rioPortIsActive()` 读取状态寄存器判断link状态 |

**rioSwiPortEnable() 操作:**
```c
// 读取端口控制寄存器
mr(channel, rioid, hop, RIO_SWITCH_PORT_CTL1(port), &regv);

// 清除lockout位
regv &= ~RIO_PORT_N_CTL_LOCKOUT;

// 设置TX/RX使能
regv |= (RIO_PORT_N_CTL_EN_RX_SER | RIO_PORT_N_CTL_EN_TX_SER);

// 写入配置
mw(channel, rioid, hop, RIO_SWITCH_PORT_CTL1(port), regv);
```

**rioSwiPortStatus() 返回值:**
| 返回值 | 含义 |
|--------|------|
| 1 | link-down (端口无连接) |
| 2 | link-ok (端口正常) |
| 3 | link-err (端口异常需恢复) |
| -1 | 维护包访问失败 |

#### 4.4.3 端口ID映射建立

对于每个成功连接的端口，执行以下映射:

```c
// 计算RIO ID
rioid = (channel << 4) | (i & 0xf);  // channel 4: 0x40-0x4F

// 获取物理ID和逻辑ID
rioGetDevPhyId(channel, rioid, 2, &phyid);  // 读取组件标签CSR
rioGetDevLgcId(channel, rioid, 2, &lgcid);

// 建立映射表
rioidMap[channel].idR2L[rioid] = lgcid;   // RIO ID -> 逻辑ID
rioidMap[channel].idL2R[lgcid] = rioid;    // 逻辑ID -> RIO ID
rioidMap[channel].idR2P[rioid] = phyid;    // RIO ID -> 物理ID

// 添加路由
rioSwiSetRoute_D(channel, 0xff, 1, lgcid, portNo);
```

### 4.5 交换机端口定义

```c
// 交换机端口定义 (swiApi.c)
static const int swiPort[18] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17};
```

| 端口 | 连接设备 |
|------|----------|
| 0-3 | 解调板0-3 (预留) |
| 4 | CPU模块 (管理) |
| 5-11 | 采集板0 从端口 |
| 12-17 | 采集板1 从端口 |

### 4.6 扫链结果示例

```
-------------- start scan --------------
channel:4
enable port:0
switch:0xff-port:0 is not linkup
enable port:1
switch:0xff-port:1 is not linkup
...
enable port:4
switch:0xff-port:4 rioId:0x40 setting route
switch:0xff-port:4 is linkup. rioId:0x40 phyid:0x123456 lgcid:0x1
enable port:5
switch:0xff-port:5 is not linkup
...
-------------- finish scan --------------
```

---

## 五、数据传输流程

### 5.1 写数据流程 (Vx7_0_RioWriteDataL)

```
应用程序
    │
    ▼
Vx7_0_RioWriteDataL(srcId, logicId, offset, pData, size)
    │
    ├── 1. 参数校验
    │       检查logicId, pData, size有效性
    │
    ├── 2. 获取物理ID
    │       rioId = getRioidL(srcId, logicId)
    │       (从ID映射表查找物理RIO ID)
    │
    ├── 3. 获取写锁
    │       sem_wait(&rioNWr_sem_mutex)
    │
    ├── 4. 分配缓冲区(如需要)
    │       nwBuf = memalign(0x10, 0x10)
    │
    ├── 5. 地址对齐处理
    │       if(offset & 0x7 == 4)  // 4字节对齐
    │           处理8字节对齐
    │
    ├── 6. 复制数据到 outbound 空间
    │       memcpy(outbInf[srcId].virtAddr, pData, sdSize)
    │
    ├── 7. 执行SRIO NWRITE
    │       p2sRioWrite(srcId, rioId, phyAddr, raddr, sdSize)
    │           │
    │           ├── 检查参数对齐
    │           ├── 循环分片传输(每片4KB)
    │           │   p2sRioNwrite() / p2sRioNwriteAlign()
    │           │       │
    │           │       ├── 写NWRITE寄存器:
    │           │       │   P2S_NWRITE_LADDR_L/H
    │           │       │   P2S_NWRITE_RADDR
    │           │       │   P2S_NWRITE_SIZE
    │           │       │   P2S_NWRITE_INFO
    │           │       │   P2S_SRC_ID
    │           │       │
    │           │       └── 写使能 P2S_NWRITE_EN=1
    │           │           │
    │           │           └── waitStatusCplted() 等待完成
    │           │               (轮询状态寄存器直到完成)
    │           │
    │           └── 返回OK/ERROR
    │
    ├── 8. 释放锁
    │       sem_post(&rioNWr_sem_mutex)
    │
    ▼
返回状态
```

### 4.2 读数据流程 (Vx7_0_RioReadDataL)

```
应用程序
    │
    ▼
Vx7_0_RioReadDataL(srcId, logicId, offset, pBuf, size)
    │
    ├── 1. 参数校验
    ├── 2. 获取物理ID
    │       rioId = getRioidL(srcId, logicId)
    ├── 3. 获取读锁
    │       sem_wait(&rioNRd_sem_mutex)
    ├── 4. 分配缓冲区
    ├── 5. 地址对齐处理
    │
    ├── 6. 执行SRIO NREAD
    │       p2sRioRead(srcId, rioId, phyAddr, raddr, sdSize)
    │           │
    │           ├── 循环分片读取(每片4KB)
    │           │   p2sRioNread() / p2sRioNreadAlign()
    │           │       │
    │           │       ├── 写NREAD寄存器:
    │           │       │   P2S_NREAD_LADDR_L/H
    │           │       │   P2S_NREAD_RADDR
    │           │       │   P2S_NREAD_SIZE
    │           │       │   P2S_NREAD_INFO
    │           │       │
    │           │       └── 写使能 P2S_NREAD_EN=1
    │           │
    │           └── 等待完成
    │
    ├── 7. 复制数据到用户缓冲区
    │       memcpy(pBuf, outbInf[srcId].virtAddr, sdSize)
    │
    ├── 8. 释放锁
    │
    ▼
返回数据
```

---

## 五、关键数据结构

### 5.1 入端口信息

```c
struct p2s_inb_t {
    unsigned long long phyAddr;  // 物理地址
    void *virtAddr;              // 虚拟地址(映射后)
};
```

### 5.2 outbound信息

```c
static struct p2s_inb_t outbInf[OUTB_NUM];  // 6个outbound
static struct p2s_inb_t inbInf[CHIP_NUM];    // 32个inbound
static struct p2s_inb_t nodeInf[CHIP_NUM];  // 节点信息
```

### 5.3 ID映射表

```c
struct rioidMap_s {
    unsigned short idR2L[0x100];  // RIO ID -> Logic ID
    unsigned short idL2R[0x400];  // Logic ID -> RIO ID
    unsigned short idR2P[0x100];  // RIO ID -> 物理ID
};
```

---

## 六、地址空间布局

```
FPGA地址空间 (0x80060000000 开始, 16MB)
├── 0x00000 - 0x0FFFF  : 系统寄存器
├── 0x10000 - 0x1FFFF  : MSI模块
├── 0x20000 - 0x2FFFF  : P2S模块
│       ├── 0x20000 + 0x10*n : 门铃寄存器(n=0-7)
│       ├── NWRITE寄存器
│       └── NREAD寄存器
├── 0x30000 - 0x3FFFF  : P2S维护
├── 0x40000 - 0x4FFFF  : 维护寄存器
│
INBOUND空间 (每个64MB)
├── Inbound 0-31 : 每个64MB地址空间
│
OUTBOUND空间
└── Outbound 0-5 : 每个64MB地址空间
```
