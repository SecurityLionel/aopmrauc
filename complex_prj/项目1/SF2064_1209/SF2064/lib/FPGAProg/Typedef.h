#ifndef _TYPEDEF_H_
#define _TYPEDEF_H_

#include <stdio.h>
#include <string.h>


/*****************************************************************************/
#define DEBUG

#ifndef NULL
#define NULL        (0)
#endif

#ifndef FALSE
#define FALSE       0
#endif

#ifndef TRUE
#define TRUE        0x55
#endif

#ifndef OK
#define OK          1
#endif

#ifndef ERROR
#define ERROR       0
#endif

#define CONST       const
#define STATIC      static

/*****************************************************************************/
#ifdef __ACOREOS__
#ifndef ERROR
#define ERROR (-1)
#endif
typedef double          DOUBLE;
typedef float           FLOAT;
typedef void			VOID;
typedef	unsigned int	UINT;
typedef	unsigned int	UINT32;
typedef unsigned int	SEM_ID;
#endif

/****************************************************************************/
typedef unsigned char   	BYTE;
typedef unsigned short  	WORD;
typedef unsigned int   		DWORD;
typedef unsigned long long  LONG;

typedef BYTE*   			PBYTE;
typedef WORD*   			PWORD;
typedef DWORD*   			PDWORD;
/*****************************************************************************/
#define BYTE2WORD(b1,b2)\
	((WORD)((BYTE)(b2)) | ((WORD)((BYTE)(b1)<<8)))
#define BYTE2DWORD(b1,b2,b3,b4)\
	((DWORD)((BYTE)(b4)) | ((DWORD)((BYTE)(b3)<<8)) | ((DWORD)((BYTE)(b2)<<16)) | ((DWORD)((BYTE)(b1)<<24)))
/****************************************************************************/
#define BYTEShift_L(a,b)\
	((BYTE)(a)<<b)
#define WORDShift_L(a,b)\
	((WORD)(a)<<b)
#define DWORDShift_L(a,b)\
	((DWORD)(a)<<b)	
/*****************************************************************************/
#define GETMIN(a,b)\
		((a>b) ? b : a)
#define GETMAX(a,b)\
		((a>b) ? a : b)	
#endif 
