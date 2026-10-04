/* Exact-build workaround for the game's ph.Cloth.Status atexit callback.
 * One byte in executable memory; no AS/cache/file patches, polling or hooks. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static const char EXPECTED_HASH[]="290760a7b8c57d4a841fb3484f3159aec8f3164cb9a797e185c60f851b51f57d";
static const BYTE CALLBACK_BYTES[16]={0x48,0x8d,0x0d,0x91,0x66,0xaa,0x02,0xe9,0xe4,0x5d,0x34,0xf8,0xcc,0xcc,0xcc,0xcc};
static const BYTE DESTRUCTOR_BYTES[16]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8d,0x05,0xa3,0x6d,0xf1,0x08,0x48,0x8b,0xd9};
static const BYTE REGISTRATION_BYTES[13]={0x48,0x8d,0x15,0x7a,0xd8,0xf2,0x08,0xff,0x90,0x98,0x00,0x00,0x00};
static HMODULE helper;
static SRWLOCK state_lock=SRWLOCK_INIT;
static BOOL enabled;
static char reason[96]="not_initialized";

static BOOL readable(const void *address,SIZE_T size) {
    MEMORY_BASIC_INFORMATION region;
    uintptr_t start=(uintptr_t)address,end=start+size;
    return start && end>=start && VirtualQuery(address,&region,sizeof(region))
        && region.State==MEM_COMMIT && !(region.Protect&(PAGE_GUARD|PAGE_NOACCESS))
        && end<=(uintptr_t)region.BaseAddress+region.RegionSize;
}

static BOOL sha256(const WCHAR *path,char output[65]) {
    BCRYPT_ALG_HANDLE algorithm=NULL;
    BCRYPT_HASH_HANDLE hash=NULL;
    HANDLE input=INVALID_HANDLE_VALUE;
    BYTE *object=NULL,*buffer=NULL,digest[32];
    DWORD size=0,got=0,bytes=0;
    BOOL okay=FALSE;
    if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,NULL,0)<0)goto done;
    if(BCryptGetProperty(algorithm,BCRYPT_OBJECT_LENGTH,(PUCHAR)&size,sizeof(size),&got,0)<0)goto done;
    object=malloc(size);buffer=malloc(1024*1024);
    if(!object || !buffer || BCryptCreateHash(algorithm,&hash,object,size,NULL,0,0)<0)goto done;
    input=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,NULL);
    if(input==INVALID_HANDLE_VALUE)goto done;
    for(;;) {
        if(!ReadFile(input,buffer,1024*1024,&bytes,NULL))goto done;
        if(!bytes)break;
        if(BCryptHashData(hash,buffer,bytes,0)<0)goto done;
    }
    if(BCryptFinishHash(hash,digest,sizeof(digest),0)<0)goto done;
    for(unsigned i=0;i<32;i++)snprintf(output+i*2,3,"%02x",digest[i]);
    okay=TRUE;
done:
    if(input!=INVALID_HANDLE_VALUE)CloseHandle(input);
    if(hash)BCryptDestroyHash(hash);
    if(algorithm)BCryptCloseAlgorithmProvider(algorithm,0);
    free(buffer);free(object);
    return okay;
}

/* This leaf callback is registered only by the game's ph.Cloth.Status static
 * initializer through atexit. Replacing its first opcode with RET prevents a
 * stale object dereference at process exit. Its operational command callback,
 * the shared console-manager destructor and all other callbacks are untouched.
 * There is no trampoline, DLL callback or resource dependency during shutdown. */
static BOOL patch_callback(BYTE *site) {
    DWORD previous=0,ignored=0;
    if(!readable(site,sizeof(CALLBACK_BYTES)) || memcmp(site,CALLBACK_BYTES,sizeof(CALLBACK_BYTES))) {
        strcpy(reason,"callback_fingerprint_differs");return FALSE;
    }
    if(!VirtualProtect(site,1,PAGE_EXECUTE_READWRITE,&previous)) {
        strcpy(reason,"callback_protection_failed");return FALSE;
    }
    *(volatile BYTE*)site=0xc3;
    BOOL flushed=FlushInstructionCache(GetCurrentProcess(),site,1);
    if(!flushed) {
        *(volatile BYTE*)site=CALLBACK_BYTES[0];
        FlushInstructionCache(GetCurrentProcess(),site,1);
        VirtualProtect(site,1,previous,&ignored);
        strcpy(reason,"instruction_flush_failed");return FALSE;
    }
    if(!VirtualProtect(site,1,previous,&ignored)) {
        *(volatile BYTE*)site=CALLBACK_BYTES[0];
        FlushInstructionCache(GetCurrentProcess(),site,1);
        VirtualProtect(site,1,previous,&ignored);
        strcpy(reason,"protection_restore_failed");return FALSE;
    }
    if(site[0]!=0xc3 || memcmp(site+1,CALLBACK_BYTES+1,sizeof(CALLBACK_BYTES)-1)) {
        strcpy(reason,"patch_verification_failed");return FALSE;
    }
    strcpy(reason,"cloth_status_exit_callback_skipped");return TRUE;
}

static BOOL initialize(void) {
    WCHAR path[32768];char digest[65];
    DWORD length=GetModuleFileNameW(NULL,path,32768);
    if(!length || length>=32768) {strcpy(reason,"host_path_unavailable");return FALSE;}
    const WCHAR *name=wcsrchr(path,L'\\');name=name?name+1:path;
    if(_wcsicmp(name,L"Paralogue-Win64-Shipping.exe")) {strcpy(reason,"unsupported_host");return FALSE;}
    if(!sha256(path,digest) || strcmp(digest,EXPECTED_HASH)) {strcpy(reason,"unsupported_game_hash");return FALSE;}
    BYTE *image=(BYTE*)GetModuleHandleW(NULL);
    MEMORY_BASIC_INFORMATION region;
    if(!image || !VirtualQuery(image+0x8f01610,&region,sizeof(region))
        || region.Type!=MEM_IMAGE || region.AllocationBase!=image) {
        strcpy(reason,"callback_image_differs");return FALSE;
    }
    if(!readable(image+0x1247400,sizeof(DESTRUCTOR_BYTES))
        || memcmp(image+0x1247400,DESTRUCTOR_BYTES,sizeof(DESTRUCTOR_BYTES))
        || !readable(image+0xffeaff,sizeof(REGISTRATION_BYTES))
        || memcmp(image+0xffeaff,REGISTRATION_BYTES,sizeof(REGISTRATION_BYTES))
        || !readable(image+0x9f2c380,sizeof(L"ph.Cloth.Status"))
        || memcmp(image+0x9f2c380,L"ph.Cloth.Status",sizeof(L"ph.Cloth.Status"))) {
        strcpy(reason,"cloth_registration_fingerprint_differs");return FALSE;
    }
    return patch_callback(image+0x8f01610);
}

static void write_status(void) {
    WCHAR path[32768];char text[256];DWORD bytes=0;
    DWORD length=GetModuleFileNameW(helper,path,32768);
    if(!length || length>=32768)return;
    WCHAR *name=wcsrchr(path,L'\\');if(!name || (size_t)(name-path)+1+wcslen(L"exit-fix-status.txt")>=32768)return;
    wcscpy(name+1,L"exit-fix-status.txt");
    FILETIME created,finished,kernel,user;
    if(!GetProcessTimes(GetCurrentProcess(),&created,&finished,&kernel,&user))return;
    uint64_t token=((uint64_t)created.dwHighDateTime<<32)|created.dwLowDateTime;
    int size=snprintf(text,sizeof(text),"FD_EXIT_FIX_1 %lu %llx %u %s\n",
        GetCurrentProcessId(),(unsigned long long)token,enabled?1u:0u,reason);
    HANDLE output=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(output!=INVALID_HANDLE_VALUE) {WriteFile(output,text,(DWORD)size,&bytes,NULL);CloseHandle(output);}
}

/* Lua C-function ABI, zero results. No Lua API or UE4SS ABI is used. */
__declspec(dllexport) int fd_exitfix_enable(void *lua_state) {
    (void)lua_state;
    AcquireSRWLockExclusive(&state_lock);
    if(!enabled)enabled=initialize();
    write_status();
    ReleaseSRWLockExclusive(&state_lock);
    return 0;
}

#ifndef FD_EXIT_FIXTURE
BOOL WINAPI DllMain(HINSTANCE instance,DWORD event,LPVOID reserved) {
    (void)reserved;
    if(event==DLL_PROCESS_ATTACH) {helper=instance;DisableThreadLibraryCalls(instance);}
    return TRUE;
}
#endif
