#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
typedef int(*Enable)(void*);
int wmain(int count,WCHAR **arguments) {
    if(count!=2)return 1;
    HMODULE helper=LoadLibraryW(arguments[1]);if(!helper)return 2;
    Enable enable=(Enable)(uintptr_t)GetProcAddress(helper,"fd_exitfix_enable");
    if(!enable)return 3;
    int result=enable(NULL);FreeLibrary(helper);
    return result;
}
