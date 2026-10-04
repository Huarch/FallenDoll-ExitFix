#define FD_EXIT_FIXTURE
#include "exit_fix.c"

static int checks;
#define CHECK(condition) do { if(!(condition)) {fprintf(stderr,"failed at line %d\n",__LINE__);return 1;}checks++; } while(0)
int main(void) {
    BYTE *page=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    CHECK(page!=NULL);
    memset(page,0xa5,4096);memcpy(page+128,CALLBACK_BYTES,16);
    DWORD old=0;
    CHECK(VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old));
    CHECK(patch_callback(page+128));
    CHECK(page[128]==0xc3 && !memcmp(page+129,CALLBACK_BYTES+1,15));
    CHECK(page[127]==0xa5 && page[144]==0xa5);
    MEMORY_BASIC_INFORMATION info;
    CHECK(VirtualQuery(page,&info,sizeof(info)) && info.Protect==PAGE_EXECUTE_READ);
    /* Execute only the private fixture's patched RET, never game code. */
    ((void(*)(void))(page+128))();checks++;
    CHECK(!patch_callback(page+128)); /* Foreign/already-patched bytes rejected. */
    CHECK(page[128]==0xc3);
    CHECK(!patch_callback(NULL));
    CHECK(VirtualProtect(page,4096,PAGE_READWRITE,&old));
    memcpy(page+128,CALLBACK_BYTES,16);page[135]^=1;
    CHECK(!patch_callback(page+128));
    CHECK(page[128]==CALLBACK_BYTES[0]);
    CHECK(VirtualProtect(page,4096,PAGE_NOACCESS,&old));
    CHECK(!patch_callback(page+128));
    CHECK(VirtualFree(page,0,MEM_RELEASE));
    /* A real production initializer must reject this isolated test executable. */
    CHECK(!initialize() && !strcmp(reason,"unsupported_host"));
    puts("{\"passed\":true,\"checks\":17,\"game_code_executed\":false}");
    return checks==17?0:2;
}
