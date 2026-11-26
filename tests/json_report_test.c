#include "common.h"

HANDLE hHeap;
COMPRESULTS CompareResult;
DWORD nCurrentTime, nLastTime, cCurrent, cEnd, NBW;
BOOL fOutSeparateObjs;
LPTSTR lpszProgramName = TEXT("Regshot");

VOID UI_UpdateProgressBar(VOID)
{
}

size_t ResultToString(LPTSTR strings[], size_t count, DWORD action, LPVOID content, BOOL isNew)
{
	LPCTSTR text = (LPCTSTR)content;
	size_t size = (_tcslen(text) + 1) * sizeof(TCHAR);
	(void)action;
	(void)isNew;
	strings[count] = MYALLOC(size);
	if (NULL == strings[count]) return count;
	memcpy(strings[count], text, size);
	return count + 1;
}

int _tmain(int argc, TCHAR* argv[])
{
	REGSHOT first = { 0 }, second = { 0 };
	COMPRESULT changed = { 0 }, added = { 0 };
	(void)argc;
	hHeap = GetProcessHeap();
	first.systemtime.wYear = 2024;
	first.systemtime.wMonth = 1;
	first.systemtime.wDay = 2;
	first.lpszComputerName = TEXT("PC \"one\"");
	first.lpszUserName = TEXT("user\\name");
	second.systemtime.wYear = 2025;
	second.systemtime.wMonth = 12;
	second.systemtime.wDay = 31;
	second.lpszUserName = TEXT("\u00e9\U0001f600");
	CompareResult.lpShot1 = &first;
	CompareResult.lpShot2 = &second;
	changed.lpContentOld = TEXT("old\nvalue");
	changed.lpContentNew = TEXT("new\tvalue \u00e9\U0001f600");
	added.lpContentNew = TEXT("C:\\test\\\"file\"");
	CompareResult.stCRHeads.lpCRValModified = &changed;
	CompareResult.stCRHeads.lpCRFileAdded = &added;
	CompareResult.stcModified.cValues = 1;
	CompareResult.stcAdded.cFiles = 1;
	CompareResult.stcChanged.cAll = 2;
	return WriteJSONReport(argv[1], TEXT("comment\r\n\"\\\x01")) ? 0 : 2;
}
