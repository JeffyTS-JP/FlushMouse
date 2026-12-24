//
// FlushMouseSub.cpp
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
#include "FlushMouseSub.h"
#include "FlushMouseLIB.h"
#include "TaskTray.h"
#include "Eventlog.h"
#include "Resource.h"
#include "CommonDef.h"
#include "..\FlushMouseDLL\EventlogData.h"
#include "..\FlushMouseDLL\ShellHookDll.h"
#include "..\MiscLIB\CRegistry.h"
#include "..\MiscLIB\CWindow.h"

//
// Define
//

//
// Global Data
//

//
// Local Data
//

//
// Local Prototype Define
//
static BOOL		bChangeHKLbySendInput(HKL hNewHKL, HKL hPreviousHKL, BOOL bForce);
static BOOL CALLBACK		bEnumChildProcChangeHKL(HWND hWnd, LPARAM lParam);
static BOOL		bSendInputSub(UINT cInputs, LPINPUT pInputs);

//
// bSettingsEx()
//
BOOL		bSettingsEx(HWND hWnd, int iCode, int iSubCode)
{
	UNREFERENCED_PARAMETER(hWnd);
	UNREFERENCED_PARAMETER(iSubCode);

	if (!Profile || !Cursor)	return FALSE;

	switch(iCode) {
		case SETTINGSEX_OK:
			Cursor->vStopIMECursorChangeThread();
			vSettingDialogApply();
			if (!Profile->bSetProfileData())	return FALSE;
			if (!Cursor->bReloadCursor())	return FALSE;
			vSettingDialogClose();
			return TRUE;
		case SETTINGSEX_CANCEL:
			vSettingDialogClose();
			if (!Cursor->bReloadCursor())	return FALSE;
			return TRUE;
		case SETTINGSEX_APPLY:
			vSettingDialogApply();
			if (!Profile->bSetProfileData())	return FALSE;
			Cursor->vSetParamFromRegistry();
			return TRUE;
		case SETTINGSEX_RELOAD_REGISTRY:
			if (!Profile->bReadProfileData())	return FALSE;
			Cursor->vSetParamFromRegistry();
			return TRUE;
		case SETTINGSEX_RELOAD_GENERAL_REGISTRY:
			if (!Profile->bReadProfileData4Mouse(iSubCode))	return FALSE;
			Cursor->vSetParamFromRegistry();
			return TRUE;
		case SETTINGSEX_RELOAD_IMEMODE_REGISTRY:
			if (!Profile->bReadProfileData4IMEMode(iSubCode))	return FALSE;
			Cursor->vSetParamFromRegistry();
			return TRUE;
		case SETTINGSEX_RELOAD_SYNTPHELPER_REGISTRY:
			if (!Profile->bReadProfileData4SynTPHelper(iSubCode))	return FALSE;
			Cursor->vSetParamFromRegistry();
			return TRUE;
		case SETTINGSEX_RELOAD_MOUSECURSOR:
			vSettingDialogApply();
			if (!Profile->bReadProfileData4Mouse())	return FALSE;
			if (!Profile->bReadProfileData4IMEMode())	return FALSE;
			if (!Cursor->bReloadCursor()) {
				vSettingDialogClose();
				bReportEvent(MSG_RESTART_FLUSHMOUSE_EVENT, APPLICATION_CATEGORY);
				PostMessage(hWnd, WM_DESTROY, (WPARAM)0, (LPARAM)0);
				return FALSE;
			}
			return TRUE;
		case SETTINGSEX_SETTINGS_CHANGE_PANE:
			return TRUE;
		case SETTINGSEX_SETTINGS_STARTED:
			return TRUE;
		case SETTINGSEX_SETTINGS_SETREGISTRY:
			vSettingDialogApply();
			return Profile->bSetProfileData4Settings();
		case SETTINGSEX_SETTINGS_GENERAL_SETREGISTRY:
			vSettingDialogApply();
			if (!Profile->bSetProfileData4Mouse())	return FALSE;
			return TRUE;
		case SETTINGSEX_SETTINGS_IMEMODE_SETREGISTRY:
			vSettingDialogApply();
			if (!Profile->bSetProfileData4IMEMode())	return FALSE;
			return TRUE;
		case SETTINGSEX_SETTINGS_CLOSE:
			if (!hGetCachedWindowByClassName(CLASS_FLUSHMOUSESETTINGS)) {
				vSettingDialogClose();
			}
			return TRUE;
		case SETTINGSEX_SYNTP_START:
			vSettingDialogApply();
			if (!Profile->bReadProfileData4SynTPHelper())	return FALSE;
			return bStartSynTPHelper(hWnd, Profile->lpstAppRegData->dwSynTPHelper1, TRUE);
		case SETTINGSEX_SYNTP_STOP:
			vSettingDialogApply();
			if (!Profile->bReadProfileData4SynTPHelper())	return FALSE;
			return bStopSynTPHelper(hWnd);
		case SETTINGSEX_SYNTP_IS_STARTED:
			if (!Profile->bReadProfileData4SynTPHelper())	return FALSE;
			if (SynTP)	return TRUE;
			else return FALSE;
		case SETTINGSEX_SYNTP_SETREGISRY:
			vSettingDialogApply();
			if (!Profile->bSetProfileData4SynTPHelper())	return FALSE;
			return TRUE;
		default:
			return FALSE;
	}
}

//
// bStartSynTPHelper()
//
BOOL		bStartSynTPHelper(HWND hWnd, DWORD dwSynTPHelper, BOOL bShowMessage)
{
	const LPAPPREGDATA lpAppRegData = (Profile && TaskTray) ? Profile->lpstAppRegData : NULL;
	if (!lpAppRegData)	return FALSE;

	lpAppRegData->bSynTPStarted1 = FALSE;
	if (SynTP == NULL)	SynTP = new CSynTP(lpAppRegData->dwSynTPPadX, lpAppRegData->dwSynTPPadY, lpAppRegData->dwSynTPEdgeX, lpAppRegData->dwSynTPEdgeY);
	if (SynTP) {
		TCHAR	szInfo[MAX_LOADSTRING];
		switch (dwSynTPHelper) {
		case SYNTPH_SENDERIPV4:
		case SYNTPH_SENDERIPV4_START:
			if (bIsPrivateAddress(lpAppRegData->szSynTPSendIPAddr1)) {
				SynTP->bStopSender();
				if (SynTP->bStartSender(g_hMainWnd, lpAppRegData->szSynTPSendIPAddr1, lpAppRegData->dwSynTPPortNo1)) {
					lpAppRegData->bSynTPStarted1 = TRUE;
					break;
				}
				else {
					if (bShowMessage) {
						LoadString(Resource->hLoad(), IDS_CANTSYTPHELPER, szInfo, MAX_LOADSTRING);
						TaskTray->bDisplayBalloon(hWnd, NIIF_WARNING, NULL, szInfo);
					}
				}
			}
			else {
				if (bShowMessage) {
					LoadString(Resource->hLoad(), IDS_NOTPRIVATEADDR, szInfo, MAX_LOADSTRING);
					TaskTray->bDisplayBalloon(hWnd, NIIF_WARNING, NULL, szInfo);
				}
			}
			delete SynTP;
			SynTP = NULL;
			break;
		case SYNTPH_SENDERHOSNAMEIPV4:
		case SYNTPH_SENDERHOSNAMEIPV4_START:
		case SYNTPH_SENDERHOSNAMEIPV6:
		case SYNTPH_SENDERHOSNAMEIPV6_START:
			if (bCheckExistHostnameIPv4(lpAppRegData->szSynTPSendHostname1, lpAppRegData->dwSynTPTimeOut)) {
				SynTP->bStopSender();
				if (SynTP->bStartSender(g_hMainWnd, lpAppRegData->szSynTPSendHostname1, lpAppRegData->dwSynTPPortNo1)) {
					lpAppRegData->bSynTPStarted1 = TRUE;
					break;
				}
				else {
					if (bShowMessage) {
						LoadString(Resource->hLoad(), IDS_CANTSYTPHELPER, szInfo, MAX_LOADSTRING);
						TaskTray->bDisplayBalloon(hWnd, NIIF_WARNING, NULL, szInfo);
					}
				}
			}
			else {
				if (bShowMessage) {
					LoadString(Resource->hLoad(), IDS_NOTHOSTNAME, szInfo, MAX_LOADSTRING);
					TaskTray->bDisplayBalloon(hWnd, NIIF_WARNING, NULL, szInfo);
				}
			}
			delete SynTP;
			SynTP = NULL;
			break;
		case SYNTPH_RECEIVERIPV4:
		case SYNTPH_RECEIVERIPV4_START:
		case SYNTPH_RECEIVERIPV6:
		case SYNTPH_RECEIVERIPV6_START:
			SynTP->vStopReceiver();
			if (SynTP->bStartReceiver(g_hMainWnd, lpAppRegData ? lpAppRegData->dwSynTPPortNo1 : 50008)) {
				if (lpAppRegData) lpAppRegData->bSynTPStarted1 = TRUE;
				break;
			}
			else {
				if (bShowMessage) {
					LoadString(Resource->hLoad(), IDS_CANTSYTPHELPER, szInfo, MAX_LOADSTRING);
					TaskTray->bDisplayBalloon(hWnd, NIIF_WARNING, NULL, szInfo);
				}
			}
			delete SynTP;
			SynTP = NULL;
			break;
		}
	}
	Profile->bSetProfileData();
	if (lpAppRegData && lpAppRegData->bSynTPStarted1) {
		TCHAR	lpszToolHints[MAX_LOADSTRING];
		_tcsncpy_s(lpszToolHints, MAX_LOADSTRING, g_szWindowTitle, _TRUNCATE);
		TCHAR	lpszBuff[MAX_LOADSTRING];
		LoadString(Resource->hLoad(), IDS_SYNTPRUNNING, lpszBuff, MAX_LOADSTRING);
		_tcsncat_s(lpszToolHints, MAX_LOADSTRING, lpszBuff, _TRUNCATE);
		TaskTray->bModifyToolHints(hWnd, lpszToolHints);
	}
	return (lpAppRegData ? lpAppRegData->bSynTPStarted1 : FALSE);
}

//
// bStopSynTPHelper()
//
BOOL		bStopSynTPHelper(HWND hWnd)
{
	if (SynTP) {
		SynTP->vStopReceiver();
		SynTP->bStopSender();
		delete SynTP;
		SynTP = NULL;
		if (Profile) {
			const LPAPPREGDATA lpAppRegData = Profile->lpstAppRegData;
			if (lpAppRegData) lpAppRegData->bSynTPStarted1 = FALSE;
			Profile->bSetProfileData();
			if (lpAppRegData && !lpAppRegData->bSynTPStarted1)	TaskTray->bModifyToolHints(hWnd, g_szWindowTitle);
			return TRUE;
		}
		return TRUE;
	}
	return FALSE;
}

//
// bCheckDrawIMEModeArea()
//
BOOL		bCheckDrawIMEModeArea(HWND hWndObserved)
{
	if (g_hMainWnd == hWndObserved)	return FALSE;
	HWND hShellTray = hGetCachedWindowByClassName(L"Shell_TrayWnd");
	if (hShellTray == hWndObserved)	return FALSE;
	POINT	pt{};
	if (GetCursorPos(&pt)) {
		if (WindowFromPoint(pt) != NULL) {
			RECT	rc{};
			if (TaskTray) {
				if (TaskTray->bGetTaskTrayWindowRect(g_hMainWnd, &rc)) {
					if (((pt.x >= rc.left) && (pt.x <= rc.right)) || ((pt.y <= rc.top) && (pt.y >= rc.bottom)))	return FALSE;
				}
			}
		}
		return TRUE;
	}
	return FALSE;
}

//
// class CRawInputDevice
//
//
//
// vRawInputMouseHandler()
//
void	CRawInputDevice::vRawInputMouseHandler(HWND hWnd, DWORD dwFlags, LPRAWINPUT lpRawInput)
{
	UNREFERENCED_PARAMETER(hWnd);
	UNREFERENCED_PARAMETER(dwFlags);

	RAWMOUSE RawMouse = (RAWMOUSE)(lpRawInput->data.mouse);
	POINT	pt{};
	if (RawMouse.ulButtons & RI_MOUSE_LEFT_BUTTON_DOWN) {
		GetCursorPos(&pt);
		Cls_OnLButtonDownEx(hWnd, pt.x, pt.y, GetForegroundWindow());
	}
	else if (RawMouse.ulButtons & RI_MOUSE_LEFT_BUTTON_UP) {
		GetCursorPos(&pt);
		Cls_OnLButtonUpEx(hWnd, pt.x, pt.y, GetForegroundWindow());
	}
	if ((RawMouse.usFlags == MOUSE_MOVE_RELATIVE) && (RawMouse.lLastX || RawMouse.lLastY)) {
		if (!Profile || !Cursor)	return;
		HWND hWndObserved = hGetObservedWnd();
		if (!hWndObserved)	return;
		if (!Cursor->bStartIMECursorChangeThreadRawInput(hWndObserved))	return;
	}
}

//
// vRawInputKeyboardHandler()
//
void	CRawInputDevice::vRawInputKeyboardHandler(HWND hWnd, DWORD dwFlags, LPRAWINPUT lpRawInput)
{
	UNREFERENCED_PARAMETER(hWnd);
	UNREFERENCED_PARAMETER(dwFlags);

	RAWKEYBOARD RawKeyboard = (RAWKEYBOARD)(lpRawInput->data.keyboard);

	BOOL	bKeyDown = !(RawKeyboard.Flags & RI_KEY_BREAK);
	if (RawKeyboard.MakeCode == KEYBOARD_OVERRUN_MAKE_CODE || RawKeyboard.VKey >= UCHAR_MAX)	return;
	WORD	wScanCode = 0;
	if (RawKeyboard.MakeCode) {
		wScanCode = MAKEWORD(RawKeyboard.MakeCode & 0x7f, ((RawKeyboard.Flags & RI_KEY_E0) ? 0xe0 : ((RawKeyboard.Flags & RI_KEY_E1) ? 0xe1 : 0x00)));
	}
	else {
		wScanCode = LOWORD(MapVirtualKey(RawKeyboard.VKey, MAPVK_VK_TO_VSC_EX));
	}

	if (bKeyDown == FALSE) {											// Key up
#define	DIFF_TIME	300
		if ((RawKeyboard.VKey == VK_OEM_IME_OFF) || (RawKeyboard.VKey == VK_OEM_IME_ON)) {
			ULONGLONG	_uuKeyRepeatTickLL = GetTickCount64();
			if ((_uuKeyRepeatTickLL - uuKeyRepeatTickLL) <= DIFF_TIME) {
				uuKeyRepeatTickLL = _uuKeyRepeatTickLL;
				return;
			}
			uuKeyRepeatTickLL = _uuKeyRepeatTickLL;
		}
#undef	DIFF_TIME
		dwPreviousVKLL = 0;												// Reset vkCode
		switch (RawKeyboard.VKey) {
			case VK_CONTROL:		// Ctrl   (0x11)
			case VK_LCONTROL:		// Ctrl L (0xa2)
			case VK_RCONTROL:		// Ctrl R (0xa3)
				if (bOnlyCtrlLL) {
					Cls_OnSysKeyDownUpEx(hWnd, KEY_ONLY_CTRLUP, bKeyDown, 1, 0);
				}
				bOnlyCtrlLL = FALSE;
				Cls_OnSysKeyDownUpEx(hWnd, (WM_USER + RawKeyboard.VKey), bKeyDown, 1, 0);
				return;
			case VK_RETURN:			// Enter (0x0d)
				bOnlyCtrlLL = FALSE;
				if (!bStartConvertingLL) {
					Cls_OnSysKeyDownUpEx(hWnd, (WM_USER + RawKeyboard.VKey), bKeyDown, 1, 0);
				}
				return;
			case VK_TAB:			// Tab (0x09)
			case VK_OEM_3:			// JP(IME/ENG) [@] / US(ENG) IME ON (0xc0) = ['] ALT + 半角/全角 or 漢字
			case VK_OEM_8:			// JP(IME/ENG) [`] / British(ENG) IME ON (0xdf) = ['] ALT + 半角/全角 or 漢字
			case VK_MENU:			// ALT (0x12)
			case VK_LMENU:			// ALT L (0xa4)
			case VK_RMENU:			// ALT R (0xa5)
			case VK_SHIFT:			// Shift (0x10)
			case VK_LSHIFT:			// Shift L (0xa0)
			case VK_RSHIFT:			// Shift R (0xa1)
			case VK_LWIN:			// Left  Win (0x5b)
			case VK_RWIN:			// Right Win (0x5c)
			case VK_KANA:			// かな (0x15)
			case VK_IME_ON:			// IME ON (0x16)
			case VK_IME_OFF:		// IME OFF (0x1a)
			case VK_F5:				// (0x74)
			case VK_F10:			// (0x79)
			case VK_OEM_BACKTAB:	// OEM Alt+カタカナ/ひらがな (0xf5)
			case VK_OEM_PA1:		// US(ENG) Non Convert (0xeb)
				bOnlyCtrlLL = FALSE;
				Cls_OnSysKeyDownUpEx(hWnd, (WM_USER + RawKeyboard.VKey), bKeyDown, 1, 0);
				return;
			case VK_OEM_ATTN:		// OEM 英数/CapsLock (0xf0)
			case VK_OEM_FINISH:		// OEM カタカナ (0xf1)
			case VK_OEM_COPY:		// OEM ひらがな (0xf2)
				bOnlyCtrlLL = FALSE;
				return;
			case VK_FF:				// US(ENG) Convert
				bOnlyCtrlLL = FALSE;
				if (!bStartConvertingLL) {
					if ((GetKeyState(VK_SHIFT) & 0x8000) || (GetKeyState(VK_LSHIFT) & 0x8000) || (GetKeyState(VK_RSHIFT) & 0x8000)) {
						Cls_OnSysKeyDownUpEx(hWnd, KEY_OEM_FINISH, bKeyDown, 1, 0);
					}
					else if (wScanCode == 0x70) {						// US(ENG) ひらがな
						Cls_OnSysKeyDownUpEx(hWnd, KEY_OEM_COPY, bKeyDown, 1, 0);
					}
					else if (wScanCode == 0x79) {						// US(ENG) 変換
						Cls_OnSysKeyDownUpEx(hWnd, KEY_CONVERT, bKeyDown, 1, 0);
					}
				}
				return;
			default:
				bOnlyCtrlLL = FALSE;
				return;
		}
	}
	else {																// Key down
#define	DIFF_TIME	300
		if ((dwPreviousVKLL == RawKeyboard.VKey) || (RawKeyboard.VKey == VK_OEM_IME_OFF) || (RawKeyboard.VKey == VK_OEM_IME_ON)
			|| (RawKeyboard.VKey == VK_OEM_FINISH) || (RawKeyboard.VKey == VK_OEM_COPY) || (RawKeyboard.VKey == VK_F9)) {
			ULONGLONG	_uuKeyRepeatTickLL = GetTickCount64();
			if ((_uuKeyRepeatTickLL - uuKeyRepeatTickLL) <= DIFF_TIME) {
				return;
			}
			uuKeyRepeatTickLL = _uuKeyRepeatTickLL;
		}
#undef	DIFF_TIME
		switch (RawKeyboard.VKey) {
			case VK_F6:				// (0x75)
			case VK_F7:				// (0x76)
			case VK_F8:				// (0x77)
			case VK_F9:				// (0x78)
				bOnlyCtrlLL = FALSE;
				dwPreviousVKLL = RawKeyboard.VKey;
				Cls_OnSysKeyDownUpEx(hWnd, (WM_USER + RawKeyboard.VKey), bKeyDown, 1, 0);
				return;
			case VK_CONTROL:		// Ctrl   (0x11)
			case VK_LCONTROL:		// Ctrl L (0xa2)
			case VK_RCONTROL:		// Ctrl R (0xa3)
				bOnlyCtrlLL = TRUE;
				return;
			case VK_MENU:			// ALT    (0x12)
			case VK_LMENU:			// ALT L  (0xa4)
			case VK_RMENU:			// ALT R  (0xa5)
				bOnlyCtrlLL = FALSE;
				return;
			case VK_CAPITAL:		// 英数/CapsLock (0x14)
				bOnlyCtrlLL = FALSE;
				dwPreviousVKLL = RawKeyboard.VKey;
				Cls_OnCheckIMEStartConvertingEx(hWnd, bStartConvertingLL, (WM_USER + RawKeyboard.VKey));
				if (!bStartConvertingLL) {
					if (bKeyboardTypeIsEP()) {
						Cls_OnSysKeyDownUpEx(hWnd, KEY_OEM_ATTN, bKeyDown, 1, 0);
					}
				}
				return;
			case VK_KANJI:			// JP(IME/ENG) Alt + 漢字	(0x19)
				bOnlyCtrlLL = FALSE;
				dwPreviousVKLL = RawKeyboard.VKey;
				bStartConvertingLL = FALSE;
				Cls_OnCheckIMEStartConvertingEx(hWnd, bStartConvertingLL, (WM_USER + RawKeyboard.VKey));
				if (!bStartConvertingLL) {
					if ((GetKeyState(VK_MENU) & 0x8000) || (GetKeyState(VK_LMENU) & 0x8000) || (GetKeyState(VK_RMENU) & 0x8000)) {
						Cls_OnSysKeyDownUpEx(hWnd, (WM_USER + RawKeyboard.VKey), !bKeyDown, 1, 0);
					}
				}
				return;
			case VK_CONVERT:		// 変換 (0x1c)
			case VK_NONCONVERT:		// 無変換 (0x1d)
				bOnlyCtrlLL = FALSE;
				dwPreviousVKLL = RawKeyboard.VKey;
				Cls_OnSysKeyDownUpEx(hWnd, (WM_USER + RawKeyboard.VKey), bKeyDown, 1, 0);
				return;
			case VK_OEM_IME_OFF:	// OEM IME OFF (0xf3)
			case VK_OEM_IME_ON:		// OEM IME ON  (0xf4)
				bOnlyCtrlLL = FALSE;
				bStartConvertingLL = FALSE;
				Cls_OnCheckIMEStartConvertingEx(hWnd, bStartConvertingLL, (WM_USER + RawKeyboard.VKey));
				if (!bStartConvertingLL) {
					if ((RawKeyboard.Message == WM_KEYDOWN)) {
						dwPreviousVKLL = RawKeyboard.VKey;
					}
					else {
						dwPreviousVKLL = 0;
						Cls_OnSysKeyDownUpEx(hWnd, (WM_USER + RawKeyboard.VKey), !bKeyDown, 1, 0);
					}
				}
				return;
			case VK_OEM_3:			// JP(IME/ENG) [@] / US(ENG) IME ON (0xc0) = ['] ALT + 半角/全角 or 漢字
			case VK_OEM_8:			// JP(IME/ENG) [`] / British(ENG) IME ON (0xdf) = ['] ALT + 半角/全角 or 漢字
				bOnlyCtrlLL = FALSE;
				dwPreviousVKLL = RawKeyboard.VKey;
				bStartConvertingLL = FALSE;
				Cls_OnCheckIMEStartConvertingEx(hWnd, bStartConvertingLL, (WM_USER + RawKeyboard.VKey));
				return;
			case VK_OEM_ATTN:		// OEM 英数/CapsLock (0xf0)
				bOnlyCtrlLL = FALSE;
				dwPreviousVKLL = 0;
				if (!bStartConvertingLL) {
					dwPreviousVKLL = RawKeyboard.VKey;
					if ((RawKeyboard.Message == WM_KEYDOWN)) {
						Cls_OnSysKeyDownUpEx(hWnd, (WM_USER + RawKeyboard.VKey), bKeyDown, 1, 0);
					}
					else {
						if ((GetKeyState(VK_SHIFT) & 0x8000) || (GetKeyState(VK_LSHIFT) & 0x8000) || (GetKeyState(VK_RSHIFT) & 0x8000)) {
							Cls_OnSysKeyDownUpEx(hWnd, KEY_OEM_FINISH, bKeyDown, 1, 0);
						}
						else {
							Cls_OnSysKeyDownUpEx(hWnd, KEY_OEM_COPY, bKeyDown, 1, 0);
						}
					}
				}
				return;
			case VK_OEM_FINISH:		// OEM カタカナ (0xf1)
				bOnlyCtrlLL = FALSE;
				dwPreviousVKLL = RawKeyboard.VKey;
				if (!bStartConvertingLL) {
					if ((RawKeyboard.Message == WM_KEYDOWN)) {
						Cls_OnSysKeyDownUpEx(hWnd, KEY_OEM_FINISH, bKeyDown, 1, 0);
					}
					else {
						Cls_OnSysKeyDownUpEx(hWnd, KEY_OEM_COPY, !bKeyDown, 1, 0);
					}
				}
				return;
			case VK_OEM_COPY:		// OEM ひらがな (0xf2)
				bOnlyCtrlLL = FALSE;
				dwPreviousVKLL = RawKeyboard.VKey;
				if (!bStartConvertingLL) {
					if ((GetKeyState(VK_SHIFT) & 0x8000) || (GetKeyState(VK_LSHIFT) & 0x8000) || (GetKeyState(VK_RSHIFT) & 0x8000)) {
						Cls_OnSysKeyDownUpEx(hWnd, KEY_OEM_FINISH, bKeyDown, 1, 0);
					}
					else {
						Cls_OnSysKeyDownUpEx(hWnd, KEY_OEM_COPY, bKeyDown, 1, 0);
					}
				}
				return;
			case VK_RETURN:			// RETURN (0x0d)
				bOnlyCtrlLL = FALSE;
				if (bStartConvertingLL) {
					bStartConvertingLL = FALSE;
					Cls_OnCheckIMEStartConvertingEx(hWnd, bStartConvertingLL, (WM_USER + RawKeyboard.VKey));
				}
				return;
			case VK_ESCAPE:			// ESC (0x1b)
			case VK_INSERT:			// INSERT (0x2d)
				bOnlyCtrlLL = FALSE;
				bStartConvertingLL = FALSE;
				Cls_OnCheckIMEStartConvertingEx(hWnd, bStartConvertingLL, (WM_USER + RawKeyboard.VKey));
				return;
			default:
				bOnlyCtrlLL = FALSE;
				if (bStartConvertingLL == FALSE) {
					if (((0x30 <= RawKeyboard.VKey) && (RawKeyboard.VKey <= 0x39))		// 「0」～「9」
						|| ((0x41 <= RawKeyboard.VKey) && (RawKeyboard.VKey <= 0x5A))	// 「A」～「Z」
						|| ((0x60 <= RawKeyboard.VKey) && (RawKeyboard.VKey <= 0x6f))	//  Ten Key
						|| ((0xba <= RawKeyboard.VKey) && (RawKeyboard.VKey <= 0xc0))	// 「: *」「; +」「, <」「- =」「. >」「/ ?」「@ `」
						|| ((0xdb <= RawKeyboard.VKey) && (RawKeyboard.VKey <= 0xde))	// 「[ {」「\ |」「- =」「^ ~」
						|| ((RawKeyboard.VKey == 0xe2))) {								// 「\ _」
						bStartConvertingLL = TRUE;
					}
					else bStartConvertingLL = FALSE;
					Cls_OnCheckIMEStartConvertingEx(hWnd, bStartConvertingLL, (WM_USER + RawKeyboard.VKey));
				}
				return;
		}
	}
}

//
// class CPowerNotification
//
CPowerNotification::CPowerNotification(HWND hWnd)
	: hSuspendResumeNotification(NULL), hPowerSettingNotification(NULL), guidPowerSettingNotification(GUID_NULL)
{
	if ((hSuspendResumeNotification = RegisterSuspendResumeNotification(hWnd, DEVICE_NOTIFY_WINDOW_HANDLE)) == NULL) {
	}
	if ((hPowerSettingNotification = RegisterPowerSettingNotification(hWnd, &guidPowerSettingNotification, DEVICE_NOTIFY_WINDOW_HANDLE)) == NULL) {
	}
}

CPowerNotification::~CPowerNotification()
{
	if (hPowerSettingNotification != NULL) {
		if (UnregisterPowerSettingNotification(hPowerSettingNotification) == 0) {
		}
	}
	hPowerSettingNotification = NULL;
	if (hSuspendResumeNotification != NULL) {
		if (UnregisterSuspendResumeNotification(hSuspendResumeNotification) == 0) {
		}
	}
	hSuspendResumeNotification = NULL;
}

//
// PowerBroadcast()
//
BOOL	CPowerNotification::PowerBroadcast(HWND hWnd, ULONG Type, POWERBROADCAST_SETTING* lpSetting)
{
	UNREFERENCED_PARAMETER(hWnd);

	switch (Type) {
		case PBT_APMSUSPEND:
			PostMessage(hWnd, WM_DESTROY, (WPARAM)NULL, (LPARAM)NULL);
			break;
		case PBT_APMRESUMEAUTOMATIC:
			break;
		case PBT_APMRESUMESUSPEND:
			bReportEvent(MSG_RESTART_FLUSHMOUSE_EVENT, POWERNOTIFICATION_CATEGORY);
			PostMessage(hWnd, WM_DESTROY, (WPARAM)NULL, (LPARAM)NULL);
			break;
		case PBT_POWERSETTINGCHANGE:
			break;
		case PBT_APMPOWERSTATUSCHANGE:
			SYSTEM_POWER_STATUS	PowerStatus{};
			if (GetSystemPowerStatus(&PowerStatus)) {
#define AC_OFFLINE	0
#define AC_ONLINE	1
#define AC_UNKNOWN	255
				switch (PowerStatus.ACLineStatus) {
					case AC_OFFLINE:
						bReportEvent(MSG_RESTART_FLUSHMOUSE_EVENT, POWERNOTIFICATION_CATEGORY);
						PostMessage(hWnd, WM_DESTROY, (WPARAM)NULL, (LPARAM)NULL);
						break;
					case AC_ONLINE:
						bReportEvent(MSG_RESTART_FLUSHMOUSE_EVENT, POWERNOTIFICATION_CATEGORY);
						PostMessage(hWnd, WM_DESTROY, (WPARAM)NULL, (LPARAM)NULL);
						break;
					case AC_UNKNOWN:
					default:
						break;
				}
			}
#undef AC_OFFLINE
#undef AC_ONLINE
#undef AC_UNKNOWN
			if (lpSetting != NULL) {
				PPOWERBROADCAST_SETTING	lpPwrSetting = reinterpret_cast<POWERBROADCAST_SETTING*>(lpSetting);
				if ((lpPwrSetting->PowerSetting == GUID_CONSOLE_DISPLAY_STATE)
					|| (lpPwrSetting->PowerSetting == GUID_MONITOR_POWER_ON)
					|| (lpPwrSetting->PowerSetting == GUID_SESSION_DISPLAY_STATUS)) {
					if (lpPwrSetting->Data[0] == 0) {
					}
					else {
					}
				}
			}
	}
	return TRUE;
}

//
// class CEventHook
//
//
BOOL				bSecureDesktopActive = FALSE;
static CEventHook*	pEventHook = NULL;

CEventHook::CEventHook()
	: hMainWnd(NULL), hEventHook(NULL), hEventHookIME(NULL), hEventHookDesktopSwitch(NULL)
{
}

CEventHook::~CEventHook()
{
	if (bEventUnset()) {
		hEventHook = NULL;
		hEventHookIME = NULL;
		hEventHookDesktopSwitch = NULL;
	}
}

//
// bEventSet()
//
BOOL		CEventHook::bEventSet(HWND hWnd)
{
	if (!hWnd)	return FALSE;
	hMainWnd = hWnd;
	pEventHook = this;

#define	EVENT_FLAGS		(WINEVENT_OUTOFCONTEXT)
	hEventHook = SetWinEventHook(
		EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND,
		NULL,
		&vHandleEvent,
		0, 0,
		EVENT_FLAGS);
	if (hEventHook == NULL)	return FALSE;

	hEventHookIME = SetWinEventHook(
		EVENT_OBJECT_TEXTSELECTIONCHANGED, EVENT_OBJECT_TEXTEDIT_CONVERSIONTARGETCHANGED,
		NULL,
		&vHandleEventIME,
		0, 0,
		EVENT_FLAGS);
	if (hEventHookIME == NULL)	return FALSE;

	bSecureDesktopActive = bIsSecureDesktopActive();
	hEventHookDesktopSwitch = SetWinEventHook(
		EVENT_SYSTEM_DESKTOPSWITCH, EVENT_SYSTEM_DESKTOPSWITCH,
		NULL,
		&vHandleEventDesktopSwitch,
		0, 0,
		EVENT_FLAGS);
	if (hEventHookDesktopSwitch == NULL)	return FALSE;

	return TRUE;
#undef	EVENT_FLAGS
}

//
// bEventUnset()
//
BOOL		CEventHook::bEventUnset()
{
	if (hEventHookDesktopSwitch) {
		if (UnhookWinEvent(hEventHookDesktopSwitch)) {
			hEventHookDesktopSwitch = NULL;
		}
	}
	if (hEventHookIME) {
		if (UnhookWinEvent(hEventHookIME)) {
			hEventHookIME = NULL;
		}
	}
	if (hEventHook) {
		if (UnhookWinEvent(hEventHook)) {
			hEventHook = NULL;
		}
	}
	if ((hEventHookDesktopSwitch == NULL) && (hEventHookIME == NULL) && (hEventHook == NULL))	return TRUE;
	return FALSE;
}

//
// vHandleEvent()
//
void CALLBACK CEventHook::vHandleEvent(HWINEVENTHOOK hook, DWORD dwEvent, HWND hWnd, LONG idObject, LONG idChild, DWORD dwEventThread, DWORD dwmsEventTime)
{
	UNREFERENCED_PARAMETER(hook);
	UNREFERENCED_PARAMETER(idObject);
	UNREFERENCED_PARAMETER(idChild);
	UNREFERENCED_PARAMETER(dwEventThread);
	UNREFERENCED_PARAMETER(dwmsEventTime);

	if (!hWnd || !pEventHook || !pEventHook->hMainWnd) return;
	if (dwEvent == EVENT_SYSTEM_FOREGROUND) {
		bIMEInConverting = FALSE;
		PostMessage(pEventHook->hMainWnd, WM_EVENT_SYSTEM_FOREGROUNDEX, (WPARAM)dwEvent, (LPARAM)hWnd);
	}
}

//
// vHandleEventIME()
//
void CALLBACK CEventHook::vHandleEventIME(HWINEVENTHOOK hook, DWORD dwEvent, HWND hWnd, LONG idObject, LONG idChild, DWORD dwEventThread, DWORD dwmsEventTime)
{
	UNREFERENCED_PARAMETER(hook);
	UNREFERENCED_PARAMETER(hWnd);
	UNREFERENCED_PARAMETER(idObject);
	UNREFERENCED_PARAMETER(idChild);
	UNREFERENCED_PARAMETER(dwEventThread);
	UNREFERENCED_PARAMETER(dwmsEventTime);

	switch (dwEvent) {
	case EVENT_OBJECT_CLOAKED:
		bIMEInConverting = FALSE;
		return;
	case EVENT_OBJECT_UNCLOAKED:
	case EVENT_OBJECT_IME_SHOW:
	case EVENT_OBJECT_IME_CHANGE:
	default:
		bIMEInConverting = TRUE;
		return;
	}
}

//
// vHandleEventDesktopSwitch()
//
void CALLBACK CEventHook::vHandleEventDesktopSwitch(HWINEVENTHOOK hook, DWORD dwEvent, HWND hWnd, LONG idObject, LONG idChild, DWORD dwEventThread, DWORD dwmsEventTime)
{
	UNREFERENCED_PARAMETER(hook);
	UNREFERENCED_PARAMETER(hWnd);
	UNREFERENCED_PARAMETER(idObject);
	UNREFERENCED_PARAMETER(idChild);
	UNREFERENCED_PARAMETER(dwEventThread);
	UNREFERENCED_PARAMETER(dwmsEventTime);

	if (dwEvent == EVENT_SYSTEM_DESKTOPSWITCH) {
		bSecureDesktopActive = bIsSecureDesktopActive();
	}
}

//
// IsSecureDesktopActive()
//
BOOL		CEventHook::bIsSecureDesktopActive() {
	HDESK hDesk = OpenInputDesktop(0, FALSE, DESKTOP_READOBJECTS);
	if (hDesk == NULL) {
		if (GetLastError() == ERROR_ACCESS_DENIED)	return TRUE;
		return FALSE;
	}
	TCHAR	szDeskName[_MAX_PATH] {};
	BOOL	bSecure = FALSE;
	if (GetUserObjectInformationW(hDesk, UOI_NAME, szDeskName, sizeof(szDeskName), NULL)) {
		if (_tcscmp(szDeskName, L"Default") != 0) {
			bSecure = TRUE;
		}
	}
	CloseDesktop(hDesk);
	return bSecure;
}

//
// class CFlushMouseHook
//
CFlushMouseHook::CFlushMouseHook()
	: hHook64Dll(NULL), bShellHook64(FALSE), bGlobalHook64(FALSE), bHook32Dll(FALSE),
	lpstProcessInformation(new PROCESS_INFORMATION[sizeof(PROCESS_INFORMATION)]())
{
}

CFlushMouseHook::~CFlushMouseHook()
{
	bHookUnset();
	lpstProcessInformation = NULL;
}
//
// bHookSet()
//
BOOL			CFlushMouseHook::bHookSet(HWND hWnd, LPCTSTR lpszDll64Name, LPCTSTR lpszExec32Name)
{
	UNREFERENCED_PARAMETER(lpszDll64Name);

	if ((bShellHook64 = bShellHookSet(hWnd)) != FALSE) {
		if ((bHook32Dll = bHook32DllStart(hWnd, lpszExec32Name)) != FALSE) {
			return TRUE;
		}
	}
	bHookUnset();
	return FALSE;
}

//
// bHookUnset()
//
BOOL		CFlushMouseHook::bHookUnset()
{
	if (bHook32Dll)			bHook32DllStop();
	if (bShellHook64)		bShellHookUnset();
	return TRUE;
}

//
// bHook32DllStart()
//
BOOL	 	CFlushMouseHook::bHook32DllStart(HWND hWnd, LPCTSTR lpszExec32Name)
{
#define	COMAMANDLINESIZE (sizeof(_T(" ")) * (sizeof(unsigned long long) + 1))
	BOOL	bRet = FALSE;
	DWORD	dwSize = 0;
	dwSize = ExpandEnvironmentStrings(lpszExec32Name, NULL, 0);
	LPTSTR	lpszBuffer = new TCHAR[dwSize];
	if (lpszBuffer) {
		dwSize = ExpandEnvironmentStrings(lpszExec32Name, lpszBuffer, dwSize);
		LPTSTR	lpszCommandLine = NULL;
		lpszCommandLine = new TCHAR[dwSize + COMAMANDLINESIZE];
		if (lpszCommandLine) {
			_sntprintf_s(lpszCommandLine, (dwSize + COMAMANDLINESIZE), _TRUNCATE, _T("%s %llu"), lpszBuffer, (unsigned long long)hWnd);
			if (lpstProcessInformation) {
				STARTUPINFO	stStartupInfo{};	stStartupInfo.cb = sizeof(STARTUPINFO);
				if ((bRet = CreateProcess(NULL, lpszCommandLine, NULL, NULL, TRUE,
					NORMAL_PRIORITY_CLASS, NULL, NULL, &stStartupInfo, lpstProcessInformation.get())) != FALSE) {
					for (int i = 5; i > 0; i--) {
						Sleep(500);
						if (FindWindow(CLASS_FLUSHMOUSE32, NULL) != NULL) {
							bHook32Dll = TRUE;
							bRet = TRUE;
							break;
						}
						else {
							bHook32Dll = FALSE;
							bRet = FALSE;
						}
					}
				}
			}
			delete[]	lpszCommandLine;
		}
		delete[]	lpszBuffer;
	}
	return bRet;
}

//
// bHook32DllStop()
//
BOOL 	CFlushMouseHook::bHook32DllStop()
{
#define	TIMEOUT	3000
	if (!bHook32Dll)	return TRUE;
	BOOL	bRet = FALSE;
	if (lpstProcessInformation != NULL) {
		HANDLE _hProcess = lpstProcessInformation.get()->hProcess;
		if (_hProcess != NULL) {
			if (!EnumWindows((WNDENUMPROC)&CFlushMouseHook::bEnumWindowsProcHookStop, (LPARAM)lpstProcessInformation.get())) {
				if (GetLastError() == ERROR_SUCCESS) {
					DWORD dwRet = WaitForSingleObject(_hProcess, TIMEOUT);
					switch (dwRet) {
					case WAIT_OBJECT_0:
						bRet = TRUE;
						break;
					case WAIT_FAILED:
					case WAIT_ABANDONED:
					case WAIT_TIMEOUT:
					default:
						TerminateProcess(_hProcess, 0);
						bRet = TRUE;
					}
					DWORD dwExitCode;
					if (!GetExitCodeProcess(_hProcess, &dwExitCode)) {
						bRet = FALSE;
					}
					if (_hProcess != NULL) {
						CloseHandle(_hProcess);
					}
				}
				if (lpstProcessInformation.get()->hThread != NULL) {
					CloseHandle(lpstProcessInformation.get()->hThread);
				}
			}
		}
	}
	bHook32Dll = FALSE;
	return bRet;
}

//
// bEnumWindowsProc()
//
BOOL CALLBACK CFlushMouseHook::bEnumWindowsProcHookStop(HWND hWnd, LPARAM lParam)
{
	LPPROCESS_INFORMATION pi = (LPPROCESS_INFORMATION)lParam;

	DWORD lpdwProcessId = 0;
	GetWindowThreadProcessId(hWnd, &lpdwProcessId);

	if (pi->dwProcessId == lpdwProcessId) {
		PostMessage(hWnd, WM_CLOSE, 0, 0);
		SetLastError(ERROR_SUCCESS);
		return FALSE;
	}
	return TRUE;
}

//
// bKeyboardTypeIsEP()
//
BOOL		bKeyboardTypeIsEP()
{
	if (GetKeyboardType(1) == 0) {
		_Post_equals_last_error_ DWORD err = GetLastError();
		if (err != 0) {
		}
		else {
			return TRUE;
		}
	}

	DWORD	dProcessID = 0;
	DWORD	dThreadID = GetWindowThreadProcessId(GetForegroundWindow(), &dProcessID);
	if (dThreadID != 0) {
		HKL	hkl = GetKeyboardLayout(dThreadID);
		if (hkl == US_ENG) {
			return TRUE;
		}
	}

#define SUBKEY	_T("SOFTWARE\\Microsoft\\Input\\Locales")
#define VALUE	_T("InputLocale")
	DWORD		dwInputLocale = 0;
	CRegistry	*CReg = new CRegistry;
	if (CReg) {
		if (!CReg->bReadSystemRegValueDWORD(HKEY_LOCAL_MACHINE, SUBKEY, VALUE, &dwInputLocale)) {
		}
		delete	CReg;
	}
	if ((dwInputLocale & 0x0000ffff) == LANG_IME)	return FALSE;
	return TRUE;
#undef SUBKEY
#undef VALUE
}

//
// bForExplorerPatcherSWS()
//
BOOL		bForExplorerPatcherSWS(HWND hForeWnd, BOOL bChangeToIME, BOOL bIMEModeForcedChange, LPHKL lpNewHKL, LPHKL lpPreviousHKL)
{
	if (hForeWnd == NULL)	return FALSE;
	BOOL	bRet = FALSE;
	HKL		hkl = NULL;
	HKL		hPreviousHKL = NULL;
	DWORD	dwProcessID = 0;
	DWORD	dwThreadID = 0;
	DWORD	dwInputLocale = 0;
	if ((dwThreadID = GetWindowThreadProcessId(hForeWnd, &dwProcessID)) != 0) {
		if ((hkl = GetKeyboardLayout(dwThreadID)) != NULL) {
			if ((dwInputLocale = Cime->dwGetInputLocale()) != 0) {
				hkl = (HKL)(((UINT64)hkl & KB_MASK) | (dwInputLocale & LANG_MASK));
				int	iKeyboardType = GetKeyboardType(1);
				if (iKeyboardType == 2)	hPreviousHKL = hkl;
				else hPreviousHKL = US_ENG;
				if ((bChangeToIME && (hkl != JP_IME)) || (hkl == US_ENG) || bIMEModeForcedChange) {
					hkl = JP_IME;
					if (ActivateKeyboardLayout(hkl, (KLF_SETFORPROCESS | KLF_REORDER)) != 0) {
						if ((hkl = GetKeyboardLayout(dwThreadID)) != NULL) {
							if (hkl != JP_IME) {
								if (bChangeHKLbySendInput(JP_IME, hkl, FALSE)) {
									hkl = JP_IME;
									if (ActivateKeyboardLayout(hkl, (KLF_SETFORPROCESS | KLF_REORDER)) != 0) {
										bRet = TRUE;
									}
								}
							}
							else {
								HWND	hWnd = hGetCachedWindowByClassName(_T("Hidemaru32Class"));
								if ((hWnd != NULL) && (hForeWnd == hWnd)) {
									hkl = US_ENG;
									bRet = FALSE;
									if (bChangeHKLbySendInput(JP_IME, hkl, FALSE)) {
										hkl = JP_IME;
										if (ActivateKeyboardLayout(hkl, (KLF_SETFORPROCESS | KLF_REORDER)) != 0) {
											bRet = TRUE;
										}
									}
								}
								else bRet = TRUE;
							}
						}
					}
				}
				else {
					if (ActivateKeyboardLayout(hkl, (KLF_SETFORPROCESS | KLF_REORDER)) != 0) {
						bRet = TRUE;
					}
				}
			}
		}
	}
	if (bRet) {
		bEnumChildProcChangeHKL(hForeWnd, (LPARAM)hkl);
		EnumChildWindows(hForeWnd, &bEnumChildProcChangeHKL, (LPARAM)hkl);
		Cime->vActivateIME(hForeWnd);
	}

	if (lpNewHKL != NULL)		*lpNewHKL = hkl;
	if (lpPreviousHKL != NULL)	*lpPreviousHKL = hPreviousHKL;
	return bRet;
}

//
// bChangeHKLbySendInput();
//
static BOOL	bChangeHKLbySendInput(HKL hNewHKL, HKL hPreviousHKL, BOOL bForce)
{
	BOOL	bRet = FALSE;
	int		iKBList = 0;
	if ((iKBList = GetKeyboardLayoutList(0, NULL)) != 0) {
		LPHKL	lpHKL = NULL;
		if ((lpHKL = new HKL[sizeof(HKL) * iKBList]) != NULL) {
			if (GetKeyboardLayoutList(iKBList, lpHKL) != 0) {
				int	iPreviousKB = 0, iNewKB = 0;
				for (int i = 0; i < iKBList; i++) {
					if (lpHKL[i] == hPreviousHKL)	iPreviousKB = i;
					if (lpHKL[i] == hNewHKL)		iNewKB = i;
				}
				int iKB = iKBList - iPreviousKB + iNewKB;
				if ((GetKeyState(VK_SHIFT) & 0x8000) || (GetKeyState(VK_LSHIFT) & 0x8000)
						|| (GetKeyState(VK_RSHIFT) & 0x8000))	iKB = iKBList - iKB;
				if ((iNewKB != iPreviousKB) || bForce) {
					LPINPUT lpInputs = NULL;
					if ((lpInputs = new INPUT[sizeof(INPUT) * (iKB * 2 + 2)]) != NULL) {
						ZeroMemory(lpInputs, sizeof(INPUT) * (iKB * 2 + 2));
						lpInputs[0].type = INPUT_KEYBOARD;	lpInputs[0].ki.wVk = VK_LWIN;
						int i = 0;
						for (; i < ((iKB * 2)); i = i + 2) {
							lpInputs[i + 1].type = INPUT_KEYBOARD;	lpInputs[i + 1].ki.wVk = VK_SPACE;
							lpInputs[i + 2].type = INPUT_KEYBOARD;	lpInputs[i + 2].ki.wVk = VK_SPACE;	lpInputs[i + 2].ki.dwFlags = KEYEVENTF_KEYUP;
						}
						lpInputs[iKB * 2 + 1].type = INPUT_KEYBOARD;	lpInputs[iKB * 2 + 1].ki.wVk = VK_LWIN;	lpInputs[iKB * 2 + 1].ki.dwFlags = KEYEVENTF_KEYUP;
						if (bSendInputSub((UINT)(iKB * 2 + 2), lpInputs)) {
							bRet = TRUE;
						}
						delete[]	lpInputs;
					}
				}
				else bRet = TRUE;
			}
			delete[]	lpHKL;
		}
	}
	return bRet;
}

//
// bEnumChildProcChangeHKL()
//
static BOOL CALLBACK bEnumChildProcChangeHKL(HWND hWnd, LPARAM lParam)
{
#define SENDMESSAGE_TIMEOUT	100
	HWND	hIMWnd = NULL;
	DWORD_PTR dwRes = 0;
	if (ActivateKeyboardLayout((HKL)lParam, KLF_SETFORPROCESS) != 0) {
		if ((hIMWnd = ImmGetDefaultIMEWnd(hWnd)) != NULL) {
			(void)SendMessageTimeout(hIMWnd, WM_INPUTLANGCHANGEREQUEST, (WPARAM)INPUTLANGCHANGE_SYSCHARSET, lParam,
									 SMTO_ABORTIFHUNG, SENDMESSAGE_TIMEOUT, &dwRes);
		}
	}
	return TRUE;
#undef SENDMESSAGE_TIMEOUT
}

//
// bCheckExistingJPIME()
//
BOOL		bCheckExistingJPIME()
{
	BOOL	bRet = FALSE;
	LPHKL	lpHKL = NULL;
	int		iKBList = 0;
	if ((iKBList = GetKeyboardLayoutList(0, NULL)) != 0) {
		if ((lpHKL = new HKL[sizeof(HKL) * iKBList]) != NULL) {
			if ((iKBList = GetKeyboardLayoutList(iKBList, lpHKL)) != 0) {
				for (int i = 0; i < iKBList; i++) {
					if (lpHKL[i] == JP_IME) {
						bRet = TRUE;
						break;
					}
				}
			}
			delete[]	lpHKL;
		}
	}
	return bRet;
}

//
// bSendInputSub()
//
static BOOL		bSendInputSub(UINT cInputs, LPINPUT pInputs)
{
	if (SendInput(cInputs, pInputs, sizeof(INPUT)) == cInputs) {
		SleepEx(10, FALSE);
		return TRUE;
	}
	return FALSE;
}

//
// bChromium_Helper()
//
BOOL	bChromium_Helper(HWND hForeWnd)
{
#define SENDMESSAGE_TIMEOUT	100
	DWORD_PTR dwRes = 0;
	DWORD	dwBeforeIMEMode = Cime->dwIMEMode(hForeWnd, FALSE);
	dwBeforeIMEMode = (dwBeforeIMEMode == IMEENG) ? IMEOFF : dwBeforeIMEMode;
	if (dwBeforeIMEMode != IMEOFF) {
		if (bIsChromium(hForeWnd)) {
			HWND    hIMWnd = NULL;
			if ((hIMWnd = ImmGetDefaultIMEWnd(hForeWnd)) != NULL) {
				(void)SendMessageTimeout(hIMWnd, WM_IME_CONTROL, (WPARAM)IMC_GETOPENSTATUS, NULL,
											SMTO_ABORTIFHUNG, SENDMESSAGE_TIMEOUT, &dwRes);
				if (dwRes != 0) {
					(void)SendMessageTimeout(hIMWnd, WM_IME_CONTROL, (WPARAM)IMC_GETSENTENCEMODE, NULL,
												SMTO_ABORTIFHUNG, SENDMESSAGE_TIMEOUT, &dwRes);
					(void)SendMessageTimeout(hIMWnd, WM_IME_CONTROL, (WPARAM)IMC_SETSENTENCEMODE, (LPARAM)IME_SMODE_PHRASEPREDICT,
												 SMTO_ABORTIFHUNG, SENDMESSAGE_TIMEOUT, &dwRes);
				}
			}
			else return FALSE;
		}
	}
	return TRUE;
#undef SENDMESSAGE_TIMEOUT
}

//
// bIsChromium()
//
BOOL	bIsChromium(HWND hForeWnd)
{
	TCHAR	szBuffer[_MAX_PATH]{};
	if (GetClassName(hForeWnd, szBuffer, _MAX_PATH) != 0 && szBuffer[0] != _T('\0')) {
		static const LPCTSTR szTargetClasses[] = { L"Chrome_RenderWidgetHostHWND", L"Chrome_WidgetWin_1" };
		if (std::any_of(std::begin(szTargetClasses), std::end(szTargetClasses), [&](const LPCTSTR szClassName) {
			return _tcscmp(szBuffer, szClassName) == 0;})) {
			return TRUE;
		}
	}
	return FALSE;
}

//
// hGetObservedWnd()
//
HWND	 	hGetObservedWnd()
{
	const LPAPPREGDATA lpAppRegData = Profile ? Profile->lpstAppRegData : NULL;
	if (!lpAppRegData)	return NULL;

	HWND	hWndObserved = NULL;
	POINT	pt{};
	if (lpAppRegData->bDisplayFocusWindowIME) {
		if ((hWndObserved = GetForegroundWindow()) == NULL)	return NULL;
	}
	else {
		if (GetCursorPos(&pt)) {
			if ((hWndObserved = WindowFromPoint(pt)) == NULL)	return NULL;
		}
		else return NULL;
	}
	return hWndObserved;
}

//
// bCreateProcess()
//
BOOL	 	bCreateProcess(LPCTSTR lpszExecName, LPTSTR lpCommandLine)
{
	BOOL	bRet = FALSE;
	DWORD	dwSize = ExpandEnvironmentStrings(lpszExecName, NULL, 0);
	LPTSTR	lpszBuffer = new TCHAR[dwSize];
	if (lpszBuffer) {
		dwSize = ExpandEnvironmentStrings(lpszExecName, lpszBuffer, dwSize);
		if (dwSize < MAX_PATH) {
			size_t	size = 0x7fff;
			size = wcsnlen_s(lpCommandLine, size);
			if ((0 < size) && (size < (size_t)((size_t)0x7fff - (size_t)dwSize - sizeof(TCHAR)))) {
				size = (size_t)dwSize + size + 2;
				LPTSTR	_lpCommandLine = new TCHAR[size];
				if (_lpCommandLine) {
					_sntprintf_s(_lpCommandLine, size, _TRUNCATE, _T("%s %s"), lpszBuffer, lpCommandLine);
					PROCESS_INFORMATION	ProcessInformation{};
					STARTUPINFO	StartupInfo{};		StartupInfo.cb = sizeof(STARTUPINFO);
#define	CREATIONFLAGS	0
					if (CreateProcess(NULL, _lpCommandLine, NULL, NULL, FALSE, CREATIONFLAGS, NULL, NULL, &StartupInfo, &ProcessInformation) != FALSE) {
						CloseHandle(ProcessInformation.hProcess);
						CloseHandle(ProcessInformation.hThread);
						bRet = TRUE;
					}
					delete[] _lpCommandLine;
				}
			}
		}
		delete[] lpszBuffer;
	}
	return bRet;
}


/* = EOF = */
