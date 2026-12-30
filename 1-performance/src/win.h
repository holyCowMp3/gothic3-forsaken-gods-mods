#pragma once
typedef void*H;
#define W __declspec(dllimport)
#define A __stdcall
W H A LoadLibraryExA(const char*,H,u32); W H A GetModuleHandleA(const char*); W int A VirtualProtect(void*,u32,u32,u32*); W void A Sleep(u32);
W H A CreateFileA(const char*,u32,u32,void*,u32,u32,H); W int A WriteFile(H,const void*,u32,u32*,void*); W int A CloseHandle(H); W void A ExitProcess(u32);
W H A CreateThread(void*,u32,void*,void*,u32,u32*); W int A QueryPerformanceCounter(void*); W int A QueryPerformanceFrequency(void*); W int A FlushInstructionCache(H,void*,u32); W H A GetCurrentProcess(void);
W int A DisableThreadLibraryCalls(H); W u32 A GetLastError(void);
W int __cdecl wsprintfA(char*,const char*,...);
void* __cdecl memset(void*d,int c,u32 n){volatile u8*p=d;while(n--)*p++=(u8)c;return d;}
void* __cdecl memcpy(void*d,const void*s,u32 n){volatile u8*p=d;const u8*q=s;while(n--)*p++=*q++;return d;}
int _fltused=0;
W void* A GetProcAddress(H,const char*); W void A SetLastError(u32); W void A GetSystemInfo(void*); W H A CreateSemaphoreA(void*,long,long,const char*); W int A ReleaseSemaphore(H,long,long*); W H A CreateEventA(void*,int,int,const char*); W int A SetEvent(H); W u32 A WaitForSingleObject(H,u32);
W int A ReadFile(H,void*,u32,u32*,void*); W int A SetFilePointerEx(H,long long,long long*,u32); W int A GetFileSizeEx(H,long long*); W int A GetFileTime(H,void*,void*,void*); W int A GetFileInformationByHandle(H,void*);
W H A FindFirstFileA(const char*,void*); W int A FindNextFileA(H,void*); W int A FindClose(H); W u32 A GetTickCount(void);
W int A DeleteFileA(const char*); W int A CreateDirectoryA(const char*,void*); W int A RemoveDirectoryA(const char*); W int A MoveFileExA(const char*,const char*,u32); W int A CopyFileA(const char*,const char*,int);
W void* A VirtualAlloc(void*,u32,u32,u32);
