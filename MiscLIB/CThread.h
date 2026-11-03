//
// CThread.h
//
//		Copyright (C) 1993- JeffyTS. All rights reserved.
//		Licensed under the GPL-2.0 License.
//
// No.      Date		    Name		    Reason & Document
// -------+-----------+-----------+-------------------------------------------- -
// #0000	2022/03/03  JeffyTS  	New edit.
//

//
// Include
//
#pragma once
#include "pch.h"

//
// Define
//

//
// Struct Define
//
typedef struct tagTHREAD_DATA {
	LPCTSTR					lpszThreadName;
	DWORD					dwThreadID;
	LPTHREAD_START_ROUTINE	lpbCallbackRoutine;
	LPVOID					lParamOption;
	DWORD					dwSleepTime;
	HANDLE					hEvent;
	HANDLE					hThread;
	BOOL volatile 			bThreadSentinel;
	LPSECURITY_ATTRIBUTES	lpstSA;
} THREAD_DATA, * PTHREAD_DATA, * LPTHREAD_DATA;

//
// Class Define
//
// CThread
//
class CThread
{
	public:
		CThread();
		CThread(const CThread& other);
		CThread& operator = (const CThread& other);
		~CThread();

	public:
		BOOL 	bRegister(LPCTSTR lpszThreadName, DWORD dwThreadID, LPTHREAD_START_ROUTINE lpbCallbackRoutine, LPVOID lParamOption, DWORD dwSleepTime);
		BOOL 	bStart();
		BOOL	bCheckSentinel();
		BOOL	bSetSentinel(BOOL bSentinel);
		BOOL	bSetThreadPriority(int nPriority) const;
		HANDLE	hGetHandle() const;

	private:
		VOID 	vUnregister();
		static unsigned __stdcall	uThreadProc(void* pArguments);

	private:
		LPTHREAD_DATA	lpstThreadData;
};

/* == EOF == */
