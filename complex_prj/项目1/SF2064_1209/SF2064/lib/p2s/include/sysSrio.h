#ifndef _SYSTEM_RapidIO_H_
#define _SYSTEM_RapidIO_H_

#if defined(__cplusplus)
extern "C" 
{
#endif

/* 检查返回失败后释放信号�? */
#define ASSERT_ERR_REL(F, SEM) do {\
	if ((F) == ERROR) {\
		sem_post(&SEM);\
		return ERROR;\
	}\
} while(0)

#define ASSERT_NUL_REL(F, SEM) do {\
	if ((F) == NULL) {\
		sem_post(&SEM);\
		return ERROR;\
	}\
} while(0)

static sem_t port_stat_sem;

/* switch交换机�??口状�? */
typedef enum {
    SW_PORT_LINK_DEF = 0,  		/* 0 默�?�是0 */
	SW_PORT_LINK_DOWN,			/* 1 link-down */
    SW_PORT_LINK_OK,         	/* 2 link-ok �?口�?�常没有错�??信息 */
    SW_PORT_LINK_ERR,          	/* 3 link-err link正常但�??口报�? */

	SW_PORT_TASK_ERR			/* 在A任务或者R任务�?�?标�?�为错�?? */
} rioSwi_port_status;

typedef struct{
	int portNo;
	rioSwi_port_status hwStatus;
	rioSwi_port_status logicStatus;
	int rioId;
	int lgcid;
	int online;
	int hop;
	unsigned char speed;			/* �?口速率, 1-1.25G 2-2.5G 3-3.125G 5-5G 6-6.25G */
	unsigned char width;			/* �?口�?�度, 1-x1 2-x2 4-x4 */
}PORT_INFO_T;

#define P2S_CHANNEL_CNT    7    // LY  pcie转srio模块的链�?�?�?
#define PORTS_CNT          3    // 29s 模块内部1800交换机使用的�?口个�?

#if defined(__cplusplus)
}
#endif
#endif
