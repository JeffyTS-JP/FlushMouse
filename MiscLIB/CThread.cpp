//
// CThread.cpp
//
//		Copyright (C) 1993- JeffyTS. All rights reserved.
//		Licensed under the GPL-2.0 License.
//
// No.      Date		    Name		    Reason & Document
// -------+-----------+-----------+-------------------------------------------- -
// #0000	2022/03/03  JeffyTS  	New edit.
//

#pragma once
#include "pch.h"
#include <process.h>
#include "CThread.h"

//
// Define
//
#define SET_THREAD_SENTINEL(bSentinel, bValue) ((BOOL)InterlockedExchange(reinterpret_cast<volatile LONG*>(&(bSentinel)), static_cast<LONG>(bValue)) != 0)
#define CHECK_THREAD_SENTINEL(bSentinel) ((BOOL)InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(&(bSentinel)), 0, 0) != 0)

//
// CThread::
//
CThread::CThread()
	: lpstThreadData(new THREAD_DATA())
{
	if (lpstThreadData) {
		ZeroMemory(lpstThreadData, sizeof(THREAD_DATA));
		lpstThreadData->lpstSA = new SECURITY_ATTRIBUTES();
		if (!lpstThreadData->lpstSA) {
			delete lpstThreadData;
			lpstThreadData = NULL;
			return;
		}
		ZeroMemory(lpstThreadData->lpstSA, sizeof(SECURITY_ATTRIBUTES));
	}
	else return;

	lpstThreadData->lpstSA->nLength = sizeof(SECURITY_ATTRIBUTES);
	lpstThreadData->lpstSA->lpSecurityDescriptor = NULL;
	lpstThreadData->lpstSA->bInheritHandle = TRUE;
}

CThread::CThread(const CThread& other)
	: lpstThreadData(new THREAD_DATA())
{
	if (lpstThreadData && other.lpstThreadData) {
		*lpstThreadData = *other.lpstThreadData;
		if (other.lpstThreadData->lpstSA) {
			lpstThreadData->lpstSA = new SECURITY_ATTRIBUTES();
			if (lpstThreadData->lpstSA) {
				*(lpstThreadData->lpstSA) = *(other.lpstThreadData->lpstSA);
			}
		}
	}
}

CThread& CThread::operator = (const CThread& other)
{
	if (this != &other) {
		if (lpstThreadData) {
			if (lpstThreadData->lpstSA) delete lpstThreadData->lpstSA;
			delete lpstThreadData;
		}
		lpstThreadData = new THREAD_DATA();
		if (lpstThreadData && other.lpstThreadData) {
			*lpstThreadData = *other.lpstThreadData;
			if (other.lpstThreadData->lpstSA) {
				lpstThreadData->lpstSA = new SECURITY_ATTRIBUTES();
				if (lpstThreadData->lpstSA) {
					*(lpstThreadData->lpstSA) = *(other.lpstThreadData->lpstSA);
				}
			}
		}
	}
	return *this;
}

CThread::~CThread()
{
	vUnregister();
	if (lpstThreadData) {
		if (lpstThreadData->lpstSA) delete lpstThreadData->lpstSA;
		delete lpstThreadData;
	}
	lpstThreadData = NULL;
}

//
// bResister()
//
BOOL 	CThread::bRegister(LPCTSTR lpszThreadName, DWORD dwThreadID, LPTHREAD_START_ROUTINE lpbCallbackRoutine, LPVOID lParamOption, DWORD dwSleepTime)
{
	if (!lpstThreadData || !lpstThreadData->lpstSA)	return FALSE;
	lpstThreadData->lpszThreadName = lpszThreadName;				lpstThreadData->dwThreadID = dwThreadID;
	lpstThreadData->lpbCallbackRoutine = lpbCallbackRoutine;		lpstThreadData->lParamOption = lParamOption;
	lpstThreadData->dwSleepTime = dwSleepTime;
	SET_THREAD_SENTINEL(lpstThreadData->bThreadSentinel, TRUE);
	lpstThreadData->hEvent = CreateEvent(NULL, FALSE, FALSE, lpstThreadData->lpszThreadName);
	if (!lpstThreadData->hEvent) return FALSE;

	uintptr_t threadHandle = _beginthreadex(lpstThreadData->lpstSA, 0, &uThreadProc, lpstThreadData, 0, reinterpret_cast<unsigned int*>(&lpstThreadData->dwThreadID));
	if (threadHandle == 0) {
		CloseHandle(lpstThreadData->hEvent);
		lpstThreadData->hEvent = NULL;
		return FALSE;
	}
	lpstThreadData->hThread = reinterpret_cast<HANDLE>(threadHandle);
	return TRUE;
}

//
// bStart()
//
BOOL 	CThread::bStart()
{
	if (!lpstThreadData || !lpstThreadData->lpstSA || !lpstThreadData->hThread || !lpstThreadData->hEvent)	return FALSE;
	SET_THREAD_SENTINEL(lpstThreadData->bThreadSentinel, TRUE);

	DWORD	dwExitCode = 0;
	if (!GetExitCodeThread(lpstThreadData->hThread, &dwExitCode)) return FALSE;
	if (dwExitCode != STILL_ACTIVE) {
		vUnregister();
		if (!bRegister(lpstThreadData->lpszThreadName, lpstThreadData->dwThreadID,
			lpstThreadData->lpbCallbackRoutine, lpstThreadData->lParamOption, lpstThreadData->dwSleepTime)) return FALSE;
	}
	return SetEvent(lpstThreadData->hEvent);
}

//
// bCheckSentinel
//
BOOL	CThread::bCheckSentinel()
{
	if (!lpstThreadData || !lpstThreadData->lpstSA || !lpstThreadData->hEvent || !lpstThreadData->hThread)	return FALSE;
	return CHECK_THREAD_SENTINEL(lpstThreadData->bThreadSentinel);
}

//
// bSetSentinel()
//
BOOL	CThread::bSetSentinel(BOOL bSentinel)
{
	if (!lpstThreadData || !lpstThreadData->lpstSA || !lpstThreadData->hEvent || !lpstThreadData->hThread)	return FALSE;
	BOOL	bRet = SET_THREAD_SENTINEL(lpstThreadData->bThreadSentinel, bSentinel);
	if (lpstThreadData->hEvent) SetEvent(lpstThreadData->hEvent);
	return bRet;
}

//
// bSetThreadPriority()
//
BOOL	CThread::bSetThreadPriority(int nPriority) const
{
	if (!lpstThreadData || !lpstThreadData->lpstSA || !lpstThreadData->hEvent || !lpstThreadData->hThread)	return FALSE;
	if (SetThreadPriority(lpstThreadData->hThread, nPriority) != 0)	return TRUE;
	return FALSE;
}

//
// hGetHandle()
//
HANDLE	CThread::hGetHandle() const
{
	if (lpstThreadData)	return lpstThreadData->hThread;
	else return NULL;
}

//
// vUnregister()
//
VOID 	CThread::vUnregister()
{
	if (!lpstThreadData || !lpstThreadData->lpstSA || !lpstThreadData->hEvent || !lpstThreadData->hThread)	return;
	SET_THREAD_SENTINEL(lpstThreadData->bThreadSentinel, FALSE);
	SetEvent(lpstThreadData->hEvent);

	HANDLE hThread = lpstThreadData->hThread;
	do {
		DWORD dwWait = MsgWaitForMultipleObjectsEx(1, &hThread, INFINITE, QS_SENDMESSAGE, 0);
		if (dwWait == WAIT_OBJECT_0) break;
		if (dwWait == WAIT_OBJECT_0 + 1) {
			MSG msg{};
			PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE | PM_QS_SENDMESSAGE);
			continue;
		}
		if (dwWait == WAIT_FAILED) {
			WaitForSingleObject(hThread, INFINITE);
			break;
		}
	} while (TRUE);

	CloseHandle(lpstThreadData->hThread);
	lpstThreadData->hThread = NULL;
	CloseHandle(lpstThreadData->hEvent);
	lpstThreadData->hEvent = NULL;
	return;
}

//
// uThreadProc()
//
unsigned __stdcall	CThread::uThreadProc(void* pArguments)
{
	LPTHREAD_DATA lpstThreadData = reinterpret_cast<LPTHREAD_DATA>(pArguments);
	if (!lpstThreadData || !lpstThreadData->lpstSA || !lpstThreadData->hEvent) return (unsigned)-3;

	BOOL bWorkSignaled = FALSE;
	do {
		if (!bWorkSignaled) {
			DWORD dwRet = WaitForSingleObject(lpstThreadData->hEvent, INFINITE);
			if (dwRet != WAIT_OBJECT_0) return (unsigned)-3;
		}
		bWorkSignaled = FALSE;
		if (!CHECK_THREAD_SENTINEL(lpstThreadData->bThreadSentinel)) break;

		if (lpstThreadData->lpbCallbackRoutine) {
			BOOL cbRet = lpstThreadData->lpbCallbackRoutine(lpstThreadData->lParamOption);
			if (!cbRet) return (unsigned)-1;
		}
		if (!CHECK_THREAD_SENTINEL(lpstThreadData->bThreadSentinel)) break;

		if (lpstThreadData->dwSleepTime != 0) {
			DWORD dwRet = WaitForSingleObject(lpstThreadData->hEvent, lpstThreadData->dwSleepTime);
			if (dwRet == WAIT_OBJECT_0) bWorkSignaled = TRUE;
			else if (dwRet != WAIT_TIMEOUT) return (unsigned)-3;
		}
	} while (TRUE);
	return 0;
}

/* = EOF = */
