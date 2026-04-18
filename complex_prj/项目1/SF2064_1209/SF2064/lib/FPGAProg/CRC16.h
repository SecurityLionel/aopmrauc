// CRC.h: interface for the CCRC class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_CRC_H__D7CA3F52_89B5_4C67_9FAF_DC41A5F22B75__INCLUDED_)
#define AFX_CRC_H__D7CA3F52_89B5_4C67_9FAF_DC41A5F22B75__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "Typedef.h"



	 void GenCRC8Table(BYTE CRC8_POLY,BYTE* pTab);
	 void GenCRC16Table(WORD CRC16_POLY,WORD* pTab);
	
	 BYTE GetCrc8(BYTE HeadCode,const BYTE* pData, DWORD nLength);
	 WORD GetCrc16(WORD HeadCOde,const BYTE* pData, DWORD nLength,BYTE Flag);


#endif // !defined(AFX_CRC_H__D7CA3F52_89B5_4C67_9FAF_DC41A5F22B75__INCLUDED_)

