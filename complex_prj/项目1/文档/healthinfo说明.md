# Health 库接口文档

## 一、库功能概述

`health` 库是系统健康管理库，负责监控和采集各板块的健康状态信息，包括：
- CPU板健康管理
- RTM板健康管理  
- 解调板(JT)健康管理
- 采集板(CJ)健康管理

---

## 二、接口函数详细说明

### 2.1 CPU板健康管理

#### get_cpu_temperature
| 项目 | 说明 |
|------|------|
| **功能** | 获取CPU核心温度 |
| **参数** | 无 |
| **返回值** | float - 摄氏度温度值，读取失败返回-1 |

```c
float get_cpu_temperature()
// 读取 /sys/class/thermal/thermal_zone0/temp 文件
// 原始值单位为毫摄氏度，除以1000转换为摄氏度
```

#### get_cpu_usage
| 项目 | 说明 |
|------|------|
| **功能** | 获取CPU使用率 |
| **参数** | 无 |
| **返回值** | float - 百分比(0-100) |

```c
float get_cpu_usage()
// 通过读取 /proc/stat 计算两次采样间的CPU使用率
// 采样间隔0.5秒
```

#### get_memory_usage
| 项目 | 说明 |
|------|------|
| **功能** | 获取内存使用情况 |
| **参数** | `total` - 输出总内存(字节)<br>`used` - 输出已用内存(字节) |
| **返回值** | void |

#### get_disk_usage
| 项目 | 说明 |
|------|------|
| **功能** | 获取磁盘使用情况 |
| **参数** | `diskInf` - disk_usage_t结构体指针 |
| **返回值** | void |

```c
struct disk_usage_t {
    double total_gb;      // 总容量(GB)
    double used_gb;       // 已使用(GB)
    double available_gb;  // 可用(GB)
};
```

#### getExBoardLinkStatus
| 项目 | 说明 |
|------|------|
| **功能** | 获取外部板块(解调板/采集板)链路状态 |
| **参数** | `jtLink` - 解调板链路状态输出<br>`cjLink` - 采集板链路状态输出 |
| **返回值** | void |

```c
struct jtLinkStatus_t {
    unsigned char chanID[4];     // 通道ID
    char chanxLink[4];            // 链路状态: 0-DOWN, 1-UP
};

struct cjLinkStatus_t {
    unsigned char chanID[2];
    char chanxLink[2];
};
```

#### getCjSw1800LinkStatus
| 项目 |说明 |
|------|------|
| **功能** | 获取采集板内部1800端口与V7的链路状态 |
| **参数** | `cpu` - cpuHealthInf_t结构体指针 |
| **返回值** | void |

#### getCpuBoardHealthInf
| 项目 | 说明 |
|------|------|
| **功能** | 获取CPU板完整健康信息 |
| **参数** | `cpu` - cpuHealthInf_t结构体指针 |
| **返回值** | void |

---

### 2.2 RTM板健康管理

#### getRtmBoardHealthInf
| 项目 | 说明 |
|------|------|
| **功能** | 获取RTM板健康信息 |
| **参数** | `rtm` - rtmHealthInf_t结构体指针 |
| **返回值** | void |

```c
struct rtmHealthInf_t {
    double temp;                  // 温度
    struct rtmFlowInf_t rtmFlowInf; // 流量信息
};

struct rtmFlowInf_t {
    unsigned int linkStatus;      // 链路状态
    unsigned int chan0RateKB;     // 通道0实时流量(KB/s)
    unsigned int chan1RateKB;     // 通道1实时流量(KB/s)
    unsigned int chan0TxNumKB;    // 通道0发送总量(KB)
    unsigned int chan1TxNumKB;    // 通道1发送总量(KB)
    unsigned int chan0RxNumKB;    // 通道0接收总量(KB)
    unsigned int chan1RxNumKB;    // 通道1接收总量(KB)
};
```

---

### 2.3 解调板健康管理

#### getJtBitInf
| 项目 | 说明 |
|------|------|
| **功能** | 获取单个解调板的详细信息 |
| **参数** | `jtInf` - jtSigleBoard_t结构体输出<br>`jtLink` - 解调板链路状态<br>`index` - 解调板索引(0-3) |
| **返回值** | void |

**读取的遥测信息：**
- FPGA版本信息(编译时间、版本号)
- Aurora接口状态(Lane Up / Channel Up)
- 温度
- 1V电压
- 1.8V电压
- DONE信号状态

---

### 2.4 采集板健康管理

#### getCjBitInf
| 项目 | 说明 |
|------|------|
| **功能** | 获取单个采集板的详细信息 |
| **参数** | `cjInf` - cjSigleBoard_t结构体输出<br>`cjLink` - 采集板链路状态<br>`cj1800Link` - 1800端口状态<br>`index` - 采集板索引(0-1) |
| **返回值** | void |

**读取的详细信息：**
- FPGA版本信息
- V7 DONE信号
- Aurora接口状态(F1/F2/F3/F4/Z7)
- SRIO链路状态
- 时钟MMCMLOCK状态
- ADC链路状态
- DDR链路状态
- 温度、电压

---

### 2.5 数据汇总

#### gatherDeviceHealthInf
| 项目 | 说明 |
|------|------|
| **功能** | 汇总所有设备的健康信息 |
| **参数** | `data` - bothHealthRecord_t结构体指针 |
| **返回值** | void |

```c
typedef struct {
    struct cpuHealthInf_t cpuHealth;    // CPU板信息
    struct rtmHealthInf_t rtmHealth;    // RTM板信息
    struct jtSigleBoard_t jtHealth[4]; // 4个解调板信息
    struct cjSigleBoard_t cjHealth[2];  // 2个采集板信息
} bothHealthRecord_t;
```

---

### 2.6 记录相关

#### recordHealthInf
| 项目 | 说明 |
|------|------|
| **功能** | 将健康信息写入文件 |
| **参数** | `data` - 健康数据指针<br>`file` - 文件指针 |
| **返回值** | void |

#### showHealthInf
| 项目 | 说明 |
|------|------|
| **功能** | 打印健康信息到控制台 |
| **参数** | `data` - 健康数据指针 |
| **返回值** | void |

---

## 三、gatherDeviceHealthInf 调用关系详解

### 3.1 函数调用流程图

```
gatherDeviceHealthInf()
    │
    ├── ① memset(data, 0, sizeof(...))  // 清空数据结构
    │
    ├── ② getCpuBoardHealthInf(&data->cpuHealth)
    │       │
    │       ├── get_cpu_temperature()        // 读取CPU温度
    │       ├── get_cpu_usage()               // 读取CPU使用率
    │       ├── get_memory_usage()            // 读取内存使用
    │       ├── get_disk_usage()              // 读取磁盘使用
    │       ├── getExBoardLinkStatus()         // 读取外部板块链路状态
    │       │       └── MAINT_RD_REG()         // 通过SRIO读取交换机端口状态
    │       ├── getCjSw1800LinkStatus()       // 读取采集板1800链路
    │       │       └── rioSwiPortStatus()     // 查询交换机端口状态
    │       └── getK7Temp()                   // 读取K7温度(p2s库)
    │
    ├── ③ getRtmBoardHealthInf(&data->rtmHealth)
    │       │
    │       ├── getV7Temp()                   // 读取V7温度(v7库)
    │       └── getRtmChannelStatus()          // 读取RTM流量(v7库)
    │
    ├── ④ for(i=0; i<4; i++)  // 遍历4个解调板
    │       getJtBitInf(&data->jtHealth[i], ...)
    │       │
    │       └── if(链路UP) 通过SRIO读取:
    │               ├── Vx7_0_RioReadDataL()  // 读取版本信息
    │               ├── Vx7_0_RioReadDataL()  // 读取编译时间
    │               ├── Vx7_0_RioReadDataL()  // 读取Aurora状态
    │               ├── Vx7_0_RioReadDataL()  // 读取温度
    │               ├── Vx7_0_RioReadDataL()  // 读取电压
    │               └── getRioidL()           // 查找物理ID
    │
    └── ⑤ for(i=0; i<2; i++)  // 遍历2个采集板
            getCjBitInf(&data->cjHealth[i], ...)
            │
            └── if(链路UP) 通过SRIO读取:
                    ├── Vx7_0_RioReadDataL()  // 读取DONE信号
                    ├── Vx7_0_RioReadDataL()  // 读取版本信息
                    ├── Vx7_0_RioReadDataL()  // 读取bit检查信息
                    └── Vx7_0_RioReadDataL()  // 读取XADC信息
```

### 3.2 每一步操作含义

| 步骤 | 函数 | 操作说明 |
|------|------|----------|
| ① | memset | 初始化数据结构，清零所有字段 |
| ② | getCpuBoardHealthInf | CPU板健康信息采集入口 |
| 2.1 | get_cpu_temperature | 读取Linux系统温度文件获取CPU温度 |
| 2.2 | get_cpu_usage | 读取/proc/stat计算CPU占用率 |
| 2.3 | get_memory_usage | 调用sysinfo()获取内存信息 |
| 2.4 | get_disk_usage | 调用statvfs()获取磁盘容量 |
| 2.5 | getExBoardLinkStatus | 通过SRIO维护通道读取交换机端口状态寄存器(0x22)，判断link状态 |
| 2.6 | getCjSw1800LinkStatus | 调用rioSwiPortStatus()查询1800交换机各端口链路状态 |
| 2.7 | getK7Temp | 通过p2s库的getK7Temp()获取FPGA温度 |
| ③ | getRtmBoardHealthInf | RTM板健康信息采集入口 |
| 3.1 | getV7Temp | 调用v7库函数获取温度 |
| 3.2 | getRtmChannelStatus | 调用v7库函数获取流量信息 |
| ④ | getJtBitInf | 解调板信息采集(每块解调板4片V7) |
| 4.1 | getRioidL | 根据逻辑ID查找物理RIO ID |
| 4.2 | Vx7_0_RioReadDataL | 通过SRIO读取各V7的遥测寄存器 |
| ⑤ | getCjBitInf | 采集板信息采集(每块采集板2片V7) |
| 5.1 | Vx7_0_RioReadDataL | 读取采集板V7的bit信息、XADC信息 |

---

## 四、数据流示意

```
+------------------+     +------------------+     +------------------+
|   /proc/stat     |     |/proc/meminfo     |     |/sys/class/thermal|
|  CPU使用率计算   |     |  内存信息        |     |   温度读取       |
+--------+---------+     +--------+---------+     +--------+---------+
         |                        |                        |
         +------------------------+------------------------+
                                  |
                          getCpuBoardHealthInf()
                                  |
         +------------------------+------------------------+
         |                        |                        |
+--------v---------+    +---------v--------+    +--------v--------+
|  SRIO交换机端口   |    |  rioSwiPortStatus|    |   p2s库 getK7Temp|
|   链路状态读取    |    |   交换机端口状态  |    |   FPGA温度      |
+--------+---------+    +---------+--------+    +--------+--------+
         |                        |                        |
         +------------------------+------------------------+
                                  |
                        gatherDeviceHealthInf()
                                  |
         +------------------------+------------------------+
         |                        |                        |
+--------v---------+    +---------v--------+    +--------v--------+
|  4个解调板信息    |    |  2个采集板信息    |    |   RTM板信息     |
| (每板4片V7)      |    |  (每板2片V7)     |    |                 |
+--------+---------+    +---------+--------+    +--------+--------+
         |                        |                        |
         +------------------------+------------------------+
                                  |
                          bothHealthRecord_t
                                  |
         +------------------------+------------------------+
         |                        |                        |
+--------v---------+    +---------v--------+    +--------v--------+
|  showHealthInf() |    |recordHealthInf() |    |   其他业务使用   |
|    控制台输出    |    |    文件记录      |    |                 |
+------------------+    +------------------+    +------------------+
```
