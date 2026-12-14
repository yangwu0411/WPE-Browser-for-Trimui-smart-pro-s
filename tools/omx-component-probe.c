#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef uint32_t (*Initialize)(void);
typedef uint32_t (*Enumerate)(char *, uint32_t, uint32_t);

int main(void)
{
    void *library = dlopen("libOmxCore.so", RTLD_NOW | RTLD_LOCAL);
    if (!library) {
        fprintf(stderr, "%s\n", dlerror());
        return 1;
    }
    Initialize init = (Initialize)dlsym(library, "OMX_Init");
    Initialize deinit = (Initialize)dlsym(library, "OMX_Deinit");
    Enumerate enumerate = (Enumerate)dlsym(library, "OMX_ComponentNameEnum");
    if (!init || !deinit || !enumerate || init())
        return 1;

    int avc = 0;
    for (uint32_t index = 0; index < 64; ++index) {
        char name[128] = {0};
        if (enumerate(name, sizeof name, index))
            break;
        printf("%s\n", name);
        if ((strstr(name, "decoder") || strstr(name, "decode")) &&
            (strstr(name, "avc") || strstr(name, "h264")))
            avc = 1;
    }
    deinit();
    dlclose(library);
    return avc ? 0 : 1;
}
