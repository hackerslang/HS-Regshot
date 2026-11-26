#pragma once
#include "common.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <process.h>

#define WM_WORKER_PROGRESS (WM_APP + 1)
#define WM_WORKER_FINISHED (WM_APP + 2)
#define WM_WORKER_EXECUTE_FN (WM_APP + 3)

#define FUNC_SHOTONLY  1
#define FUNC_SHOTSAVE 2
#define FUNC_LOAD 3
#define FUNC_SAVE 4
#define FUNC_COMPARE 5
#define FUNC_SHOTONLY1 6
#define FUNC_SHOTSAVE1 7
#define FUNC_SHOTONLY2 8
#define FUNC_SHOTSAVE2 9

#define NOSHOT 0
#define SHOT1 1
#define SHOT2 2

typedef struct {
    HWND hWnd; // Main window handle to send messages back to
    unsigned int hFunc;
    void* func;
    void* funcArgs;
    HANDLE hCancelEvent;
} WorkerData;

BOOL INIT_WorkerCancelEvent(VOID);
VOID CloseWorkerCancelEvent(VOID);

DWORD WINAPI WorkerThreadProc(LPVOID lpParam);

DWORD DoShotOnly(WorkerData* data);
DWORD DoShotSave(WorkerData* data);
DWORD DoLoad(WorkerData* data);