#include "p2sFunc.h"
#include "p2sDevInfo.h"

#define FPGA_BAR_ADDR 0x80060000000
#define SIZE_1M (1024 * 1024)

#define INB_TOTAL_SIZE (8 * 256 * RESREVE_SIZE_1MB)

static int fd;
int p2sFd;

void *fpgaAddr;
static struct p2s_inb_t outbInf[OUTB_NUM];
static struct p2s_inb_t inbInf[CHIP_NUM];
static struct p2s_inb_t nodeInf[CHIP_NUM];

// void *reservMem;

int alignCnt = 7;
int alignSizeArray[7] = {256, 128, 64, 32, 16, 8, 4};

static int *nwBuf = NULL;
static int *nrBuf = NULL;
static sem_t rioNRd_sem_mutex;
static sem_t rioNWr_sem_mutex;
static sem_t rio_rdwr_sem;
static sem_t rio_Maint_sem;
static sem_t rio_db_sem;

long long combineAddr(struct ly_p2s_inf inf)
{
	long long rtn;

	rtn = inf.offset;
	rtn <<= 32;
	rtn |= inf.val;

	return rtn;
}

unsigned int initP2s(void)
{
	int i = 0;
	struct ly_p2s_inf p2s;

	fd = open(DEV_PATH, O_RDWR);
	if (fd < 0)
	{
		printf("Failed to open device\n");
		return -1;
	}

	p2sFd = open("/dev/mem", O_RDWR);
	if (p2sFd < 0)
	{
		printf("Failed to open /dev/mem\n");
		return -1;
	}

	// for(; i < OUTB_NUM; i++){
	// 	p2s.offset = 0;
	// 	p2s.val = i;
	// 	ioctl(fd, GET_PHY_ADDR, &p2s);

	// 	physAddr[i] = combineAddr(p2s);
	// 	if (!physAddr[i])
	// 	{
	// 		printf("Failed get phy addr\n");
	// 		return -1;
	// 	}

	// 	printf("[DBG] %d outbAddr:0x%x\n", i, physAddr[i]);
	// }

	if (sem_init(&rioNRd_sem_mutex, 0, 1) < 0)
	{
		printf("sem_init err\n\n");
		return ERROR;
	}

	if (sem_init(&rioNWr_sem_mutex, 0, 1) < 0)
	{
		printf("maint_sem_init err\n\n");
		return ERROR;
	}

	if (sem_init(&rio_rdwr_sem, 0, 1) < 0)
	{
		printf("rdwr_sem_init err\n\n");
		return ERROR;
	}

	if (sem_init(&rio_Maint_sem, 0, 1) < 0)
	{
		printf("Maint_sem_init err\n\n");
		return ERROR;
	}

	if (sem_init(&rio_db_sem, 0, 1) < 0)
	{
		printf("Maint_sem_init err\n\n");
		return ERROR;
	}

	fpgaAddr = (void *)mmap(NULL, 16 * RESREVE_SIZE_1MB, PROT_READ | PROT_WRITE, MAP_SHARED, p2sFd, 0x80060000000);
	if (fpgaAddr == MAP_FAILED)
	{
		printf("fpgaAddr mmap failed\n");
		return ERROR;
	}

	if (nrBuf == NULL)
	{
		nrBuf = memalign(0x10, 0x10);
	}

	return fd;
}

unsigned int getoutbAddr(void)
{
	struct ly_p2s_inf p2s;
	int index = 0;

	for(; index < OUTB_NUM; index++){
		p2s.offset = 0;
		p2s.val = index;
		ioctl(fd, GET_PHY_ADDR, &p2s);
		outbInf[index].phyAddr = combineAddr(p2s);

//        printf("%d OUTB:%lx\n", index, outbInf[index].phyAddr);

        outbInf[index].virtAddr = (void *)mmap(NULL, RES_SIZE * RESREVE_SIZE_1MB, PROT_READ | PROT_WRITE, MAP_SHARED, fd, (8 + index) * RES_SIZE * RESREVE_SIZE_1MB);
		if (outbInf[index].virtAddr == MAP_FAILED)
		{
			printf("%d outb mmap failed\n", index);
            while(1){
                if(index < 0){
                    return ERROR;
                }
                munmap(outbInf[index].virtAddr, RES_SIZE * RESREVE_SIZE_1MB);
                printf("munmap %d outbound space\n", index);
                index--;
            }
		}
	}

    return OK;
}

unsigned int getInbAddr(int index)
{
	struct ly_p2s_inf p2s;

	if (index < 0 || index > CHIP_NUM)
	{
		printf("%s %d ERR:    wrong index:%d\n", __FUNCTION__, __LINE__, index);
		return ERROR;
	}

	p2s.offset = 0;
	p2s.val = index;
	ioctl(fd, INIT_INBOUND, &p2s);
	inbInf[index].phyAddr = combineAddr(p2s);

	inbInf[index].virtAddr = (void *)mmap(NULL, RES_SIZE * RESREVE_SIZE_1MB, PROT_READ | PROT_WRITE, MAP_SHARED, fd, index * RES_SIZE * RESREVE_SIZE_1MB);
	if (inbInf[index].virtAddr == MAP_FAILED)
	{
		printf("%d inb mmap failed\n", index);
		return ERROR;
	}
	else
	{
		//        printf("%d mmap ok\n", index);
		return OK;
	}
}

unsigned int getNodeAddr(int index)
{
	struct ly_p2s_inf p2s;

	if (index < 0 || index > 8)
	{
		printf("%s %d ERR:    wrong index:%d\n", __FUNCTION__, __LINE__, index);
		return ERROR;
	}

	p2s.offset = 0;
	p2s.val = index;
	ioctl(fd, GET_NODE_ADDR, &p2s);
	nodeInf[index].phyAddr = combineAddr(p2s);

	nodeInf[index].virtAddr = (void *)mmap(NULL, 128 * RESREVE_SIZE_1MB, PROT_READ | PROT_WRITE, MAP_SHARED, fd, INB_TOTAL_SIZE + index * 128 * RESREVE_SIZE_1MB);
	if (nodeInf[index].virtAddr == MAP_FAILED)
	{
		printf("%d node mmap failed\n", index);
		return ERROR;
	}
	else
	{
		//        printf("%d mmap ok\n", index);
		return OK;
	}
}

long getNodeVirtAddr(int index)
{
	if (index < 0 || index > 8)
	{
		printf("%s %d ERR:    wrong index:%d\n", __FUNCTION__, __LINE__, index);
		return ERROR;
	}

	if (nodeInf[index].virtAddr)
	{

		printf("[DBG %s %d] 0x%llx\n", __FUNCTION__, __LINE__, nodeInf[index].phyAddr);

		return (long)nodeInf[index].virtAddr;
	}
	else
	{
		printf("%s %d ERR:   %d no valid virtual addr to use\n", __FUNCTION__, __LINE__, index);
		return NULL;
	}
}

long getInbVirtAddr(int index)
{
	if (index < 0 || index > CHIP_NUM)
	{
		printf("%s %d ERR:    wrong index:%d\n", __FUNCTION__, __LINE__, index);
		return ERROR;
	}

	if (inbInf[index].virtAddr)
	{
		//                printf("[DBG %s %d] 0x%llx\n", __FUNCTION__, __LINE__, inbInf[index].phyAddr);

		return (long)inbInf[index].virtAddr;
	}
	else
	{
		printf("%s %d ERR:   %d no valid virtual addr to use\n", __FUNCTION__, __LINE__, index);
		return NULL;
	}
}

void initChannel(unsigned short channel, unsigned short id)
{
	if (mw(channel, 0xff, 0, 0x60, (id << 16 | id)) == ERROR)
	{
		printf("channel:%d init failed\n", channel);
	}
}

unsigned int checkFpgaInbInval(int index)
{
	unsigned int high, low;
	P2S_RD_REG((P2S_INBOUND_ADDR_H + index * 2), high);
	P2S_RD_REG((P2S_INBOUND_ADDR_L + index * 2), low);

	if ((high == (inbInf[index].phyAddr >> 32) & 0xFFFFFFFF) && (low == (inbInf[index].phyAddr & 0xFFFFFFFF)))
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

unsigned int initFpgaInbRegs(unsigned int moduleNum, unsigned char *chanId)
{
	unsigned int i = 0;
	unsigned int index;
	unsigned char modouleId;

	for (i = 0; i < moduleNum; i++)
	{
		index = i;
		modouleId = chanId[i];

		if (getInbAddr(index) == 0)
		{
			continue;
		}
		else
		{
			if (!checkFpgaInbInval(index))
			{
				if (p2sRioInboundInit(index) == 0)
				{
					printf("ERR:    get NO.%d init p2s inbound register FAILED\n\n", index);
				}
				else
				{
					mapInb2Srio(index, modouleId);
				}
			}
		}
	}
}

void destroyFd(void)
{
	close(fd);
}

#if 0
unsigned int pcieRdReg(unsigned int offset)
{
    struct ly_p2s_inf p2s;

    p2s.offset = offset;
    p2s.val    = 0;

    return ioctl(fd, GET_FPGA_VAL, &p2s);
}

void pcieWrReg(unsigned int offset, unsigned int val)
{
    struct ly_p2s_inf p2s;

    p2s.offset = offset;
    p2s.val    = val;

    ioctl(fd, SET_FPGA_VAL, &p2s);
}
#else
unsigned int pcieRdReg(unsigned int offset)
{
	return *(unsigned int *)(fpgaAddr + offset);
}

void pcieWrReg(unsigned int offset, unsigned int val)
{
	*(unsigned int *)(fpgaAddr + offset) = val;
}
#endif

unsigned int waitDoorBell(void)
{
	ioctl(fd, WAIT_DOORBELL, NULL);

	return pcieRdReg(0x20000 + 0x10 * 4);
}

void getMsiCount(struct ly_p2s_inf *p2s)
{
	p2s->offset = 0;
	p2s->val = 0;

	ioctl(fd, GET_MSI_COUNT, p2s);
}

/*
 *锟斤拷锟斤拷,
 *	锟斤拷锟斤拷-1锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷
 */
static int checkoutNWArgs(unsigned int laddr, unsigned int raddr, unsigned int byte)
{
	int sdByte = 0;

	if (byte % 4)
	{
		sdByte = ((byte / 4) + 1) * 4;
		printf("data len is is not aligned with 4 bytes. %d %d", byte, sdByte);
	}
	else
	{
		sdByte = byte;
	}
	if (byte > 0x4000000)
	{
		printf("data len is large than 16MB. byte:0x%x", byte);
		return ERROR;
	}
	if (laddr % 4)
	{
		printf("laddr is not aligned with 4 bytes. laddr:0x%x", laddr);
		return ERROR;
	}
	if (raddr % 4)
	{
		printf("SRIO addr is not aligned with 4 bytes. raddr:0x%x \n", raddr);
		return ERROR;
	}
	return sdByte;
}

static int checkoutNRArgs(unsigned int laddr, unsigned int raddr, unsigned int byte)
{
	int sdByte = 0;

	if (byte % 4)
	{
		sdByte = ((byte / 4) + 1) * 4;
		printf("data len is is not aligned with 4 bytes. %d %d", byte, sdByte);
	}
	else
	{
		sdByte = byte;
	}
	if (byte > 0x4000000)
	{
		printf("data len is large than 16MB. byte:0x%x", byte);
		return ERROR;
	}
	if (laddr % 4)
	{
		printf("laddr is not aligned with 4 bytes. laddr:0x%x", laddr);
		return ERROR;
	}
	if (raddr % 4)
	{
		printf("SRIO addr is not aligned with 4 bytes. raddr:0x%x \n", raddr);
		return ERROR;
	}
	return sdByte;
}

unsigned long getMsTime(void)
{
	struct timeval tv = {0};

	if (gettimeofday(&tv, NULL))
	{
		printf("get tick err\r\n");
		return ERROR;
	}

	return (unsigned long)(tv.tv_sec * 1000 + tv.tv_usec / 1000);
}

/*
 *ï¿½ï¿½ï¿½ï¿½nread/nwrite/doorbell/msgï¿½ï¿½ï¿½ï¿½
 */
static int waitStatusCplted(unsigned int reg)
{
	int tmo = 10;
	unsigned long end;
	unsigned long start = getMsTime();
	unsigned int status = 0;
	do
	{
		end = getMsTime();
		if (abs(end - start) > tmo)
		{
			printf("@@@@wait cplted timeout. reg:0x%x status:0x%x start:%d end:%d tmo:%d\n", reg, status, start, end, end - start);
			P2S_RD_REG(reg, status);
			if (status != 0x1) /* ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ */
				return ERROR;
		}
		status = 0;
		__sync_synchronize();
		P2S_RD_REG(reg, status);
		__sync_synchronize();

		// printf("status %x\n", status);
	} while ((status != 1) && (status != 3));

	if (status == 0x3) /* ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ */
		return ERROR;

	return OK;
}

/*
 *ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿??
 */
static int waitMantCplted(int channel, unsigned int reg)
{
	unsigned int tmo_100ms = 100;
	unsigned long start = getMsTime();
	unsigned int status = 0;
	unsigned int tmoCnt = 0;

	do
	{
		if (abs(getMsTime() - start) > tmo_100ms)
		{
			if (tmoCnt++ >= 10)
			{
				printf("wait cplted timeout. 0x%x\n", status);
				return ERROR;
			}
			usleep(2);
		}
		status = 0;
		__sync_synchronize();
		MAINT_RD_REG(channel, reg, status);
		__sync_synchronize();
		if (status == 3)
		{
			printf("%s %d status:%x time:%dms\n", __FUNCTION__, __LINE__, status, (getMsTime() - start));
		}
	} while ((status != 1) && (status != 3));

	if (status == 0x3) /* ï¿½ï¿½ï¿?? */
		return ERROR;

	return OK;
}

int clearInboundRegs(int index)
{
	P2S_WR_REG((P2S_INBOUND_ADDR_L + index * 2), 0);
	P2S_WR_REG((P2S_INBOUND_ADDR_H + index * 2), 0);
}

int p2sRioInboundInit(int index)
{
	if (index < 0 || index > CHIP_NUM)
	{
		printf("%s %d ERR:    wrong index:%d\n", __FUNCTION__, __LINE__, index);
		return ERROR;
	}

	P2S_WR_REG((P2S_INBOUND_ADDR_L + index * 2), inbInf[index].phyAddr & 0xFFFFFFFF);
	P2S_WR_REG((P2S_INBOUND_ADDR_H + index * 2), (inbInf[index].phyAddr >> 32) & 0xFFFFFFFF);
	return OK;
}

void showInbound(void)
{
	unsigned int low, high;
	int i = 0;

	for (; i < 8; i++)
	{
		P2S_RD_REG((P2S_INBOUND_ADDR_L + i * 2), low);
		P2S_RD_REG((P2S_INBOUND_ADDR_H + i * 2), high);
		printf("DBG:     %d    %08x  %08x\n", i, high, low);
	}
}

int mapInb2Srio(int index, unsigned char modouleId)
{
	if (index < 0 || index > 8)
	{
		printf("%s %d ERR:    wrong index:%d\n", __FUNCTION__, __LINE__, index);
		return ERROR;
	}

	P2S_WR_REG((P2S_MAP_SRIO2INB + index), modouleId);

	return OK;
}

static int p2sRioNwrite(unsigned short srcId, unsigned short dstid, unsigned long long laddr, unsigned int raddr, unsigned int len)
{
	unsigned int status = 0;
	unsigned int cnt = 0;

	P2S_WR_REG(P2S_NWRITE_LADDR_L, laddr & 0xFFFFFFFF);
	P2S_WR_REG(P2S_NWRITE_LADDR_H, (laddr >> 32) & 0xFFFFFFFF);
	P2S_WR_REG(P2S_NWRITE_RADDR, raddr);
	P2S_WR_REG(P2S_NWRITE_SIZE, len);
	P2S_WR_REG(P2S_NWRITE_INFO, dstid);
	P2S_WR_REG(P2S_SRC_ID, srcId);

	__sync_synchronize();
	P2S_WR_REG(P2S_NWRITE_EN, 1);

	if (waitStatusCplted(P2S_NWRITE_STATUS) != OK)
	{
		printf("nwrite timeOut. dstid:0x%x laddr:0x%llx raddr:0x%x len:0x%x.\n",
			   dstid, laddr, raddr, len);
		return ERROR;
	}
	return OK;
}

static int p2sRioNwriteAlign(unsigned short srcId, unsigned short dstid, unsigned long long laddr, unsigned int raddr, unsigned int len)
{
	unsigned int alignSize = 0;
	unsigned int rLen = 0;
	unsigned int pos = 0;
	int i;

	/* ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½,ï¿½ï¿½ï¿½ï¿½256/128/64...ï¿½ï¿½ï¿½ï¿½ */
	for (i = 0; i < alignCnt; i++)
	{
		alignSize = alignSizeArray[i];
		rLen = len - pos;
		rLen = rLen / alignSize * alignSize;
		if (rLen > 0)
		{
			if (p2sRioNwrite(srcId, dstid, laddr, raddr, rLen) != OK)
				return ERROR;
			pos += rLen;
			raddr += rLen;
			laddr += rLen;
		}
	}
	return OK;
}

/******************************************************************
 *ï¿½ï¿½ï¿½ï¿½:srioWrite
 *ï¿½ï¿½ï¿½ï¿½:srio nwrite
 *ï¿½ï¿½ï¿½ï¿½:dstid-ï¿½ï¿½ï¿½ï¿½id
 *		laddr-ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½,ï¿½ï¿½4ï¿½ï¿½ï¿½ï¿½
 *		raddr-srioï¿½ï¿½ï¿½ï¿½
 *		byte-ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
 *ï¿½ï¿½ï¿½ï¿½:ï¿½ï¿½ï¿½ï¿½OK,ï¿½ï¿½ï¿½ï¿½ERROR
 *ï¿½ï¿½ï¿½ï¿½:ï¿??
 ******************************************************************/
int p2sRioWrite(unsigned short srcId, unsigned short dstid, unsigned long long laddr, unsigned int raddr, unsigned int byte)
{
	//	int size = 64 * 1024 * 1024;
	int size = 4 * 1024;
	int cnt;
	int i = 0;

	int sdByte = checkoutNWArgs(laddr, raddr, byte);
	if (sdByte <= 0)
		return ERROR;

	// if (down_interruptible(&dev->sem)){
	//     return -ERESTARTSYS;
	// }

	sem_wait(&rio_rdwr_sem);

	if (1)
	{
		cnt = (sdByte / size);
		for (i = 0; i < cnt; i++)
		{
			if (p2sRioNwrite(srcId, dstid, (unsigned long long)(laddr + i * size), (raddr + i * size), size) == ERROR)
				goto _err;
		}
		cnt = (sdByte % size);
		if (cnt)
		{
			if (p2sRioNwriteAlign(srcId, dstid, (unsigned long long)(laddr + i * size), (raddr + i * size), cnt) == ERROR)
			{
				goto _err;
			}
		}
	}

	// up(&dev->sem);
	sem_post(&rio_rdwr_sem);

	return OK;

_err:
	// up(&dev->sem);
	sem_post(&rio_rdwr_sem);

	return ERROR;
}

/*
 *ï¿½ï¿½RIO Nreadï¿½ï¿½
 */
static int p2sRioNread(unsigned short srcId, unsigned short dstid, unsigned long long laddr, unsigned int raddr, unsigned int len)
{
	P2S_WR_REG(P2S_NREAD_LADDR_L, laddr & 0xFFFFFFFF);
	P2S_WR_REG(P2S_NREAD_LADDR_H, (laddr >> 32) & 0xFFFFFFFF);
	P2S_WR_REG(P2S_NREAD_RADDR, raddr);
	P2S_WR_REG(P2S_NREAD_SIZE, len);
	P2S_WR_REG(P2S_NREAD_INFO, dstid);
	P2S_WR_REG(P2S_SRC_ID, srcId);

	__sync_synchronize();
	P2S_WR_REG(P2S_NREAD_EN, 1);

	if (waitStatusCplted(P2S_NREAD_STATUS) != OK)
	{
		printf("nread timeOut. dstid:0x%x laddr:0x%x raddr:0x%x len:0x%x.",
			   dstid, laddr, raddr, len);
		return ERROR;
	}
	return OK;
}

/*
 *ï¿½ï¿½Nreadï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿??
 *	ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½,lenï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿??4Kï¿??
 */
static int p2sRioNreadAlign(unsigned short srcId, unsigned short dstid, unsigned long long laddr, unsigned int raddr, unsigned int len)
{
	unsigned int alignSize = 0;
	unsigned int rLen = 0;
	unsigned int pos = 0;
	int i;

	/* ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½,ï¿½ï¿½ï¿½ï¿½256/128/64...ï¿½ï¿½ï¿½ï¿½ */
	for (i = 0; i < alignCnt; i++)
	{
		alignSize = alignSizeArray[i];
		rLen = len - pos;
		rLen = rLen / alignSize * alignSize;
		if (rLen > 0)
		{
			if (p2sRioNread(srcId, dstid, laddr, raddr, rLen) != OK)
				return ERROR;
			pos += rLen;
			raddr += rLen;
			laddr += rLen;
		}
	}
	return OK;
}

/*
 *ï¿½ï¿½ï¿½ï¿½:srioRead
 *ï¿½ï¿½ï¿½ï¿½:srio nread
 *ï¿½ï¿½ï¿½ï¿½:dstid-ï¿½ï¿½ï¿½ï¿½id
 *		laddr-ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½,ï¿½ï¿½4ï¿½ï¿½ï¿½ï¿½
 *		raddr-srioï¿½ï¿½ï¿½ï¿½
 *		byte-ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
 *ï¿½ï¿½ï¿½ï¿½:ï¿½ï¿½ï¿½ï¿½OK,ï¿½ï¿½ï¿½ï¿½ERROR
 *ï¿½ï¿½ï¿½ï¿½:ï¿??
 */
int p2sRioRead(unsigned short srcId, unsigned short dstid, unsigned long long laddr, unsigned int raddr, unsigned int byte)
{
	//	int size = 64 * 1024 *1024;
	int size = 4 * 1024; /* once read max size 4KB */
	int cnt = 0;
	int i = 0;

	int sdByte = checkoutNRArgs(laddr, raddr, byte);
	if (sdByte <= 0)
		return ERROR;

	sem_wait(&rio_rdwr_sem);
	if (1)
	{ /* ï¿½ï¿½ï¿½ï¿½-ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ */
		cnt = (sdByte / size);

		for (i = 0; i < cnt; i++)
		{
			if (p2sRioNread(srcId, dstid, (laddr + i * size), (raddr + i * size), size) == ERROR)
			{
				// rioTransErrDeal(dstid);
				goto _err;
			}

			//			nrBuf[0] = outBoundOffset[srcId];
			// read(fd, nrBuf + (i * size) / 4, size);
		}
		cnt = (sdByte % size);
		if (cnt)
		{
			if (p2sRioNreadAlign(srcId, dstid, (laddr + i * size), (raddr + i * size), cnt) == ERROR)
			{
				// rioTransErrDeal(dstid);
				goto _err;
			}

			//			nrBuf[0] = outBoundOffset[srcId];
			// read(fd, nrBuf + (i * size) / 4, cnt);
		}
	}

	sem_post(&rio_rdwr_sem);

	return OK;

_err:
	sem_post(&rio_rdwr_sem);
	return ERROR;
}

/*
 *ï¿½ï¿½ï¿½ï¿½: RIOï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
 *ï¿½ï¿½ï¿½ï¿½: logicId,ï¿½ï¿½ï¿½ï¿½logic ID
 *		offset,ï¿½ï¿½ï¿½ï¿½
 *		pData,ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
 *		size,ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
 *ï¿½ï¿½ï¿½ï¿½: 0,ï¿½ï¿½	ï¿½ï¿½,ï¿½ï¿½
 *ï¿½ï¿½ï¿½ï¿½: 1,ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½4ï¿½ï¿½ï¿??,ï¿½IOï¿½ï¿½
 *		2,ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½4ï¿½ï¿½ï¿??,ï¿½DMAï¿½ï¿½
 */
int RioWriteDataL(unsigned short srcId, unsigned short logicId, const int offset, const char *pData, int size)
{
	unsigned short rioId = getRioidL(srcId, logicId);
	int sdSize = size;
	int raddr = offset;
	int ret;

	if(srcId > (OUTB_NUM - 1)){
		printf("invaild srcId:%d\n", srcId);
		return ERROR;
	}
	/* ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿?? */
	if ((!logicId) || (!pData) || (!size) || (!rioId))
	{
		printf("error! logicId:0x%x rioid:0x%x offset:0x%x pBuf:0x%x nwriteSize:0x%x\n",
			   logicId, rioId, offset, (unsigned int)pData, size);
		return ERROR;
	}

	sem_wait(&rioNWr_sem_mutex);

	if (nwBuf == NULL)
		nwBuf = memalign(0x10, 0x10);

	/* FPGAï¿½ï¿½ï¿??8ï¿½ï¿½ï¿½ï¿½ */
	if ((offset & 0x7) == 4)
	{
		raddr = offset & 0xfffffff8;
		sdSize = 8;
		memcpy((char *)nwBuf, pData, 4);
		nwBuf[1] = nwBuf[0];

		memcpy((char *)outbInf[srcId].virtAddr, nwBuf, sdSize);
		ret = p2sRioWrite(srcId, rioId, outbInf[srcId].phyAddr, raddr, sdSize);
		sem_post(&rioNWr_sem_mutex);
		return ret;
	}

	if (size == 4)
	{
		sdSize = 8;
	}

	memcpy((char *)outbInf[srcId].virtAddr, pData, sdSize);
	/* ï¿½ï¿½fpga p2sï¿½ï¿½ï¿?? */
	p2sRioWrite(srcId, rioId, outbInf[srcId].phyAddr, raddr, sdSize);

	sem_post(&rioNWr_sem_mutex);
}

/*
 *ï¿½ï¿½ï¿½ï¿½: ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½RapidIOï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
 *ï¿½ï¿½ï¿½ï¿½: logicId,ï¿½ï¿½ï¿½ï¿½logic ID
 *		offset,ï¿½ï¿½ï¿½ï¿½
 *		pData,ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
 *		size,ï¿½ï¿½ï¿½ï¿½
 *ï¿½ï¿½ï¿½ï¿½: 0,ï¿½ï¿½	ï¿½ï¿½,ï¿½ï¿½
 *ï¿½ï¿½ï¿½ï¿½: 1,ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½4ï¿½ï¿½ï¿??,ï¿½IOï¿½ï¿½
 *		2,ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½4ï¿½ï¿½ï¿??,ï¿½DMAï¿½ï¿½
 */
int RioReadDataL(unsigned short srcId, unsigned short logicId, const int offset, char *pBuf, const int size)
{
	unsigned short rioid = getRioidL(srcId, logicId);
	int raddr = offset;
	int sdSize = size;
	int sizeAjd = size; // ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
	int ret = 0;

	if(srcId > (OUTB_NUM - 1)){
		printf("invaild srcId:%d\n", srcId);
		return ERROR;
	}

	/* ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿?? */
	if ((!logicId) || (!pBuf) || (!size) || (!rioid))
	{
		printf("error! logicId:0x%x rioid:0x%x offset:0x%x pBuf:0x%x nreadSize:0x%x\n",
			   logicId, rioid, offset, (unsigned int)pBuf, size);
		return ERROR;
	}

	if (nrBuf == NULL)
	{
		nrBuf = memalign(0x10, 0x10);
	}

	sem_wait(&rioNRd_sem_mutex);

	unsigned int res = offset & 0x7;

	/* 地址�?4字节对齐,需要�?�理一�? */
	if (res == 4)
	{
		raddr = offset & 0xfffffff8;
		sdSize = 8;
		ret = p2sRioRead(srcId, rioid, outbInf[srcId].phyAddr, raddr, sdSize);
		//                memcpy((int *)nrBuf, 0, 4);

		// memcpy((char *)pBuf, (char *)&nrBuf[1], 4);
		memcpy((char *)pBuf, (char *)(outbInf[srcId].virtAddr) + 4, 4);
		
		//		printf("lgcid:0x%x rioid:0x%x offset:0x%x size:0x%x raddr:0x%x size:0x%x 0x%x-0x%x", \
			logicId, rioid, offset, size, raddr, sdSize, nrBuf[0], nrBuf[1]);
		sem_post(&rioNRd_sem_mutex);

		return ret;
	}

	else if (res == 0)
	{ /* 这是正常的地址8字节对齐 */
		if (sizeAjd < 8)
		{
			sdSize = 8;
			ret |= p2sRioRead(srcId, rioid, outbInf[srcId].phyAddr, raddr, sdSize);

			// memcpy((char *)pBuf, (char *)nrBuf, sizeAjd);
			memcpy((char *)pBuf, (char *)(outbInf[srcId].virtAddr), sizeAjd);
		}
		else
		{
			ret |= p2sRioRead(srcId, rioid, outbInf[srcId].phyAddr, raddr, sdSize);
			// memcpy((char *)pBuf, (char *)nrBuf, sdSize);
			memcpy((char *)pBuf, (char *)(outbInf[srcId].virtAddr), sdSize);
		}
	}
	sem_post(&rioNRd_sem_mutex);

	//	printf("\nlgcid:0x%x rioid:0x%x offset:0x%x size:0x%x 0x%08x\n", logicId, rioid, raddr, sdSize, *(volatile unsigned int *)pBuf);
	return ret;
}

int p2sRioMrd(int channel, unsigned short dstid, int hop, int reg)
{
	int ret;

	sem_wait(&rio_Maint_sem);

	MAINT_WR_REG(channel, RIO_MAINT_ADDR, 0x10100);
	MAINT_WR_REG(channel, RIO_MAINT_WRDATA, 0x20000 | dstid);
	MAINT_WR_REG(channel, RIO_MAINT_RDWR_EN, RIO_MAINT_WREN);

#if 1
	if (waitMantCplted(channel, RIO_MAINT_STATUS) != OK)
	{
		printf("mRd rioid:0x%x hop:%d reg:0x%x failed.\n", dstid, hop, reg);
		goto _err;
	}
#else
	usleep(10);
#endif

	MAINT_WR_REG(channel, RIO_MAINT_ADDR, (hop << 24) | reg);
	MAINT_WR_REG(channel, RIO_MAINT_RDWR_EN, RIO_MAINT_RDEN);

#if 1
	if (waitMantCplted(channel, RIO_MAINT_STATUS) != OK)
	{
		printf("mRd rioid:0x%x hop:%d reg:0x%x failed.\n", dstid, hop, reg);
		goto _err;
	}
#else
	usleep(10);
#endif

	MAINT_RD_REG(channel, RIO_MAINT_RDDATA, ret);

	sem_post(&rio_Maint_sem);
	return ret;

_err:

	sem_post(&rio_Maint_sem);
	sleep(1);
	return ERROR;
}

int p2sRioMwr(int channel, unsigned short dstid, unsigned int hop, unsigned int reg, unsigned int regv)
{
	sem_wait(&rio_Maint_sem);

	MAINT_WR_REG(channel, RIO_MAINT_ADDR, 0x10100);
	MAINT_WR_REG(channel, RIO_MAINT_WRDATA, 0x20000 | dstid);
	MAINT_WR_REG(channel, RIO_MAINT_RDWR_EN, RIO_MAINT_WREN);

#if 1
	if (waitMantCplted(channel, RIO_MAINT_STATUS) != OK)
	{
		printf("mWr rioid:0x%x hop:%d reg:0x%x failed.\n", dstid, hop, reg);
		goto _err;
	}
#else
	usleep(10);
#endif

	MAINT_WR_REG(channel, RIO_MAINT_ADDR, (hop << 24) | reg);
	MAINT_WR_REG(channel, RIO_MAINT_WRDATA, regv);
	MAINT_WR_REG(channel, RIO_MAINT_RDWR_EN, RIO_MAINT_WREN);

#if 1
	if (waitMantCplted(channel, RIO_MAINT_STATUS) != OK)
	{
		printf("mWr rioid:0x%x hop:%d reg:0x%x failed.\n", dstid, hop, reg);
		goto _err;
	}
#else
	usleep(10);
#endif

	sem_post(&rio_Maint_sem);
	return OK;

_err:

	sem_post(&rio_Maint_sem);
	sleep(1);
	return ERROR;
}

/******************************************************************
 *ï¿½ï¿½ï¿½ï¿½:srioDbSend
 *ï¿½ï¿½ï¿½ï¿½:ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
 *ï¿½ï¿½ï¿½ï¿½:dstid-ï¿½ï¿½ï¿½ï¿½id
 *		dnval-ï¿½ï¿½ï¿½ï¿½
 *ï¿½ï¿½ï¿½ï¿½:ï¿½ï¿½ï¿½ï¿½OK,ï¿½ï¿½ï¿½ï¿½ERROR
 *ï¿½ï¿½ï¿½ï¿½:ï¿??
 ******************************************************************/
int p2sRioDbSend(unsigned short srcId, unsigned short dstid, unsigned short dbVal)
{
	sem_wait(&rio_db_sem);
	P2S_WR_REG(P2S_DOORBELL_DSTID, dstid);
	P2S_WR_REG(P2S_DOORBELL_INFO, dbVal);
	P2S_WR_REG(P2S_SRC_ID, srcId);
	P2S_WR_REG(P2S_DOORBELL_REQ, 1);
	if (waitStatusCplted(P2S_DOORBELL_STATUS) != OK)
	{
		printf("send doorbell timeOut. dstid:0x%x dbVal:0x%x\n", dstid, dbVal);
		sem_post(&rio_db_sem);
		return ERROR;
	}
	sem_post(&rio_db_sem);
	return OK;
}

int p2s_pcieRequstIdSet(int bdf)
{
	P2S_WR_REG(PCIe_REQUESTER_ID, bdf);
	return bdf;
}

/* ï¿½ï¿½ï¿½ï¿½ */
void rioInboundInit(void)
{
	int i = 0;
	for (; i < 8; i++)
	{
		if (p2sRioInboundInit(i) != OK)
		{
			printf("NO.%d init inb err\n", i);
		}

		printf("NO.%d inb addr:0x%llx\n", i, inbInf[i].phyAddr);
	}
}

void getK7Version(void)
{
	int version = -1;
	int year, mon, day, hour, min, sec;

	version = pcieRdReg(SYS_TOP_BASE + FPGA_VERSION);
	if (version < 0)
	{
		printf("ERR:    invalid k7 program version\n");
		return;
	}

	year = pcieRdReg(SYS_TOP_BASE + COMPILE_YEAR_H);
	year <<= 8;
	year |= pcieRdReg(SYS_TOP_BASE + COMPILE_YEAR_L);

	mon = pcieRdReg(SYS_TOP_BASE + COMPILE_MONTH);
	day = pcieRdReg(SYS_TOP_BASE + COMPILE_DAY);
	hour = pcieRdReg(SYS_TOP_BASE + COMPILE_HOUR);
	min = pcieRdReg(SYS_TOP_BASE + COMPILE_MINU);
	sec = pcieRdReg(SYS_TOP_BASE + COMPILE_SEC);

	printf("DBG:    K7 PROGRAM VERSION:  %x\n", version);
	printf("DBG:    K7 COMPILE TIMEINFO: %04d-%02d-%02d %02d:%02d:%02d\n", year, mon, day, hour, min, sec);
}
