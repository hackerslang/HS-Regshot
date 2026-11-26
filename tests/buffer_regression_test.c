/* From a Visual Studio Developer Command Prompt, run from the repository root:
   cl /nologo /W4 /D_UNICODE /DUNICODE /Gy /I HackerslangsRegShot tests\buffer_regression_test.c HackerslangsRegShot\fileshot.c /link /OPT:REF advapi32.lib
   buffer_regression_test.exe
   Repeat without /D_UNICODE /DUNICODE for the ANSI build. */
#include "common.h"

HANDLE hHeap;

#define CHECK(condition) do { \
	if (!(condition)) { \
		_ftprintf(stderr, TEXT("Check failed at line %d: %s\n"), __LINE__, TEXT(#condition)); \
		return 1; \
	} \
} while (0)

static int CheckPath(LPFILECONTENT node, LPCTSTR expected, size_t extra)
{
	LPTSTR path = GetWholeFileName(node, extra);
	int result = (NULL == path || 0 != _tcscmp(path, expected));
	if (NULL != path) MYFREE(path);
	return result;
}

static int TestFileNames(void)
{
	FILECONTENT root = { 0 }, parent = { 0 }, child = { 0 }, other = { 0 };
	LPTSTR empty;

	root.lpszFileName = TEXT("C:");
	root.cchFileName = _tcslen(root.lpszFileName);
	parent.lpszFileName = TEXT("parent");
	parent.cchFileName = _tcslen(parent.lpszFileName);
	parent.lpFatherFC = &root;
	child.lpszFileName = TEXT("child");
	child.cchFileName = _tcslen(child.lpszFileName);
	child.lpFatherFC = &parent;
	other.lpszFileName = TEXT("unrelated");
	other.cchFileName = _tcslen(other.lpszFileName);

	/* Simulate stale links left by a previous traversal. */
	root.lpPrevFC = &other;
	parent.lpPrevFC = &child;
	child.lpPrevFC = &other;
	CHECK(0 == CheckPath(&child, TEXT("C:\\parent\\child"), 0));
	CHECK(0 == CheckPath(&parent, TEXT("C:\\parent"), 8));
	CHECK(0 == CheckPath(&root, TEXT("C:"), 0));
	CHECK(root.lpPrevFC == &other && parent.lpPrevFC == &child && child.lpPrevFC == &other);

	empty = GetWholeFileName(NULL, 2);
	CHECK(NULL != empty);
	CHECK(empty[0] == 0 && empty[1] == 0 && empty[2] == 0);
	MYFREE(empty);
	return 0;
}

static int TestRegistryCapacity(void)
{
	TCHAR keyPath[128];
	const TCHAR childName[] = TEXT("LongSubkeyName");
	struct { TCHAR name[4]; TCHAR guard[8]; } buffer;
	HKEY parent = NULL, child = NULL;
	DWORD capacity, i;
	LONG status;
	int failed = 0;

	_sntprintf_s(keyPath, _countof(keyPath), _TRUNCATE,
		TEXT("Software\\RegshotBufferTest_%lu_%lu"),
		(unsigned long)GetCurrentProcessId(), (unsigned long)GetTickCount());
	status = RegCreateKeyEx(HKEY_CURRENT_USER, keyPath, 0, NULL, 0,
		KEY_READ | KEY_WRITE, NULL, &parent, NULL);
	CHECK(ERROR_SUCCESS == status);
	status = RegCreateKeyEx(parent, childName, 0, NULL, 0,
		KEY_READ | KEY_WRITE, NULL, &child, NULL);
	if (ERROR_SUCCESS != status) {
		RegCloseKey(parent);
		RegDeleteKey(HKEY_CURRENT_USER, keyPath);
		CHECK(ERROR_SUCCESS == status);
	}
	RegCloseKey(child);

	for (i = 0; i < _countof(buffer.guard); ++i) buffer.guard[i] = (TCHAR)'X';
	capacity = (DWORD)TCHAR_CAPACITY_FROM_BYTES(sizeof(buffer.name));
	status = RegEnumKeyEx(parent, 0, buffer.name, &capacity, NULL, NULL, NULL, NULL);
	if (ERROR_MORE_DATA != status ||
		TCHAR_CAPACITY_FROM_BYTES(sizeof(buffer.name)) != _countof(buffer.name)) failed = 1;
	for (i = 0; i < _countof(buffer.guard); ++i) {
		if (buffer.guard[i] != (TCHAR)'X') failed = 1;
	}

	RegDeleteKey(parent, childName);
	RegCloseKey(parent);
	RegDeleteKey(HKEY_CURRENT_USER, keyPath);
	CHECK(!failed);
	return 0;
}

int _tmain(void)
{
	hHeap = GetProcessHeap();
	if (TestFileNames() || TestRegistryCapacity()) return 1;
	_tprintf(TEXT("Buffer regression tests passed.\n"));
	return 0;
}
