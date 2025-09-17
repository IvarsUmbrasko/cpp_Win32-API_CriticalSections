#undef UNICODE
#include <windows.h>
#include <stdio.h>
#include "resource.h"
#include "TBuffer.h"

#pragma warning(disable : 4996)

TBuffer Buffer;
BOOL Terminate = false;
HANDLE procHandle;
HANDLE procThread;
HWND hMain;
HWND hGraphWnd;
DWORD exitCode;
HANDLE pThread;
HICON hIcon;

LRESULT CALLBACK GraphWndProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK MainWndProc(HWND, UINT, WPARAM, LPARAM);


int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
	hIcon = (HICON)LoadImage(hInstance, MAKEINTRESOURCE(IDI_OS), IMAGE_ICON, 32, 32, 0);
	WNDCLASS wc = { 0 };
	wc.lpfnWndProc = GraphWndProc;
	wc.lpszClassName = "GRAPH";
	RegisterClass(&wc);
	DialogBox(hInstance, MAKEINTRESOURCE(IDD_MAINDIALOG), NULL, DLGPROC(MainWndProc));
	UnregisterClass("GRAPH", hInstance);
	return 0;
}

bool BrowseFileName(HWND Wnd, char* FileName) {
	OPENFILENAME ofn = { 0 };
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = Wnd;
	ofn.lpstrFilter = ("All\0*.*\0");
	ofn.lpstrFile = FileName;
	ofn.nMaxFile = MAX_PATH;
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
	ofn.lpstrDefExt = "exe";

	return GetOpenFileName(&ofn);
}

void CreateProcess(HWND wnd) {
	char buf[100];
	GetDlgItemText(wnd, IDC_COMMANDLINE, buf, 100);
	STARTUPINFO si;
	ZeroMemory(&si, sizeof(si));
	si.cb = sizeof(si);

	PROCESS_INFORMATION pi;
	ZeroMemory(&pi, sizeof(pi));

	if (CreateProcess(NULL, buf, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
		procHandle = pi.hProcess;
		procThread = pi.hThread;
	}
}

DWORD FileTimeToMilliseconds(FILETIME ft) {
	ULARGE_INTEGER i;
	i.LowPart = ft.dwLowDateTime;
	i.HighPart = ft.dwHighDateTime;
	return i.QuadPart / 10000;
}

void GetTime() {
	FILETIME startTime, endTime, kernel, user, seckernel,secuser;

	GetProcessTimes(procHandle, &startTime, &endTime, &kernel, &user);
	DWORD tr1 = GetTickCount64();
	DWORD tu1 = FileTimeToMilliseconds(user);
	DWORD tk1 = FileTimeToMilliseconds(kernel);

	Sleep(100);

	GetProcessTimes(procHandle, &startTime, &endTime, &kernel, &user);
	DWORD tr2 = GetTickCount64();
	DWORD tu2 = FileTimeToMilliseconds(user);
	DWORD tk2 = FileTimeToMilliseconds(kernel);

	TBufItem newItem;
	newItem.tu = 100 * (tu2 - tu1) / (tr2 - tr1);
	newItem.tk = 100 * (tk2 - tk1) / (tr2 - tr1);

	Buffer.Put(newItem);
}

DWORD WINAPI ProcessThread(LPVOID lpParameter) {
	Terminate = false;
	Buffer.Clear();
	CreateProcess(hMain);
	SetTimer(hMain, NULL, 125, NULL);
	EnableWindow(GetDlgItem(hMain, IDC_TERMINATE), TRUE);
	EnableWindow(GetDlgItem(hMain, IDC_START), FALSE);

	while (!Terminate) {
		GetTime();
		if (GetExitCodeProcess(procHandle, &exitCode)) {
			if (exitCode == 0) {
				break;
			}
		}
		Sleep(50);
	}

	if (procHandle != NULL) {
		TerminateProcess(procHandle, exitCode);
		WaitForSingleObject(procHandle, INFINITE);
		CloseHandle(procHandle);
		CloseHandle(procThread);
		procHandle = NULL;
		procThread = NULL;
	}
	KillTimer(hMain, NULL);
	EnableWindow(GetDlgItem(hMain, IDC_TERMINATE), FALSE);
	EnableWindow(GetDlgItem(hMain, IDC_START), TRUE);

	return 0;
}


LRESULT CALLBACK GraphWndProc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) {
	switch (Msg) {
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC dc = BeginPaint(hWnd, &ps);
		RECT rect;
		GetClientRect(hWnd, &rect);
		HBRUSH blue_brush = CreateSolidBrush(RGB(0, 0, 255));
		SelectObject(dc, blue_brush);

		int maxPercent = Buffer.getPercentage();
		char maxBuffer[10];
		sprintf(maxBuffer, "%d%%", maxPercent);
		SetDlgItemText(hMain, IDC_MAX, maxBuffer);

		int midPercent = maxPercent / 2;
		char midBuffer[10];
		sprintf(midBuffer, "%d%%", midPercent);
		SetDlgItemText(hMain, IDC_MID, midBuffer);

		Rectangle(dc, rect.left, rect.top, rect.right, rect.bottom);
		Buffer.Draw(dc, rect);
		DeleteObject(blue_brush);
		EndPaint(hWnd, &ps);
	}
	return 0;
	case WM_MOUSEWHEEL:
	{
		int delta = GET_WHEEL_DELTA_WPARAM(wParam);
		int maxPercent;
		if (delta > 0) {
			Buffer.setPercentage(Buffer.getPercentage() + 10);
		}
		else {
			Buffer.setPercentage(Buffer.getPercentage() - 10);
		}

		maxPercent = Buffer.getPercentage();

		if (maxPercent > 100) {
			Buffer.setPercentage(100);
		}
		else if (maxPercent < 10) {
			Buffer.setPercentage(10);
		}
		InvalidateRect(hGraphWnd, NULL, TRUE);

	}
	return 0;
	case WM_LBUTTONDOWN:
		SetFocus(hGraphWnd);
		return 0;
	}
	return DefWindowProc(hWnd, Msg, wParam, lParam);
}

BOOL CALLBACK MainWndProc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) {
	switch (Msg) {
	case WM_INITDIALOG:
		hMain = hWnd;
		hGraphWnd = GetDlgItem(hWnd, IDC_GRAPH);

		EnableWindow(GetDlgItem(hWnd, IDC_TERMINATE), FALSE);
		{
			SendMessage(hWnd, WM_SETICON, ICON_BIG, (LPARAM)hIcon);
			SendMessage(hWnd, WM_SETICON, ICON_SMALL, (LPARAM)hIcon);
			char filename[MAX_PATH] = "notepad.exe";
			SetDlgItemText(hWnd, IDC_COMMANDLINE, filename);
		}

		return TRUE;
	case WM_TIMER:
		InvalidateRect(GetDlgItem(hMain, IDC_GRAPH), NULL, FALSE);
		return TRUE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDC_START:
			pThread = CreateThread(NULL, 0, ProcessThread, NULL, 0, NULL);
			return TRUE;
		case IDC_TERMINATE:
			Terminate = true;
			Sleep(10);
			CloseHandle(pThread);
			pThread = NULL;
			return TRUE;
		case IDC_BROWSE:
		{
			char filename[MAX_PATH] = "";
			if (BrowseFileName(hWnd, filename))
			{
				SetDlgItemText(hWnd, IDC_COMMANDLINE, filename);
			}
		}
		return TRUE;
		case IDOK:
			DestroyWindow(hWnd);
			return TRUE;
		}
		return FALSE;
	case WM_DESTROY:
		Terminate = true;
		Sleep(10);
		if (procHandle != NULL) {
			CloseHandle(procHandle);
		}
		if (procThread != NULL) {
			CloseHandle(procThread);
		}
		CloseHandle(pThread);
		PostQuitMessage(0);
		return TRUE;
	}
	return FALSE;
}

