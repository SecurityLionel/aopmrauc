#include "p2sDevInfo.h"
#include "p2sFunc.h"

struct rioidMap_s rioidMap[8];
static unsigned int g_globPhyid;

extern int mw(int channel, int destId, int hop, unsigned int offset, unsigned int val);
extern int mr(int channel, int destId, int hop, unsigned int offset, unsigned int *pVal);

unsigned short getRioidL(unsigned short channel, unsigned short lgcid)
{
	return rioidMap[channel].idL2R[lgcid];
}

void initRioIdL(unsigned short channel, unsigned short rioid, unsigned short lgcid, unsigned short phyid)
{
    rioidMap[channel].idR2L[rioid] = lgcid;
    rioidMap[channel].idL2R[lgcid] = rioid;
    rioidMap[channel].idR2P[rioid] = phyid;
}

unsigned int rioSetGlobPhyId(unsigned int phyid)
{
	g_globPhyid = phyid;
	return g_globPhyid;
}

int rioSetLocalLgcId(int channel, unsigned short logicId)
{
	reg6cUnion ctcsr = {0};
        ASSERT_ERROR(mr(channel, 0xFF, 0, RIO_COMPONENT_TAG_CSR, &ctcsr.ctcsr));
	ctcsr.bit.logicId = logicId;
	rioSetGlobPhyId(ctcsr.ctcsr);
        return mw(channel, 0xFF, 0, RIO_COMPONENT_TAG_CSR, ctcsr.ctcsr);
}

int rioGetLocalLgcId(int channel)
{
	reg6cUnion ctcsr = {0};
        ASSERT_ERROR(mr(channel, 0xFF, 0, RIO_COMPONENT_TAG_CSR, &ctcsr.ctcsr));

    return  ctcsr.ctcsr;
}
