#ifndef __P2S_DEVINFO_H__
#define __P2S_DEVINFO_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "rio-common.h"

#define ASSERT_ERROR(F) do {\
	if ((F) == ERROR) {\
		printf("%s:%d assert error.\n", __FUNCTION__, __LINE__);\
		return ERROR;\
	}\
} while(0)

struct rioidMap_s {
	unsigned short idR2L[0x100];	/* 由rioid映射logicid, 下标是rioid,元素是logicid */
	unsigned short idL2R[0x400];	/* 由logicid映射rioid, 下标是logicid,元素是rioid */
	unsigned short idR2P[0x100];	/* 由rioid查找物理ID */
};

unsigned short getRioidL(unsigned short channel, unsigned short  lgcid);
void initRioIdL(unsigned short channel, unsigned short rioid, unsigned short lgcid, unsigned short phyid);
int rioSetLocalLgcId(int channel, unsigned short logicId);
int rioGetLocalLgcId(int channel);

#ifdef __cplusplus
}
#endif

#endif

