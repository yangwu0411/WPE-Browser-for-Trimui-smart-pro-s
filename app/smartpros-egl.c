#include <dlfcn.h>
#include <fcntl.h>
#include <pthread.h>
#include <unistd.h>

static pthread_once_t egl_once = PTHREAD_ONCE_INIT;
static pthread_once_t gbm_once = PTHREAD_ONCE_INIT;
static void *(*mali_get_display)(void *);
static void *gbm_display;

static void load_egl(void)
{
    void *library = dlopen("libmali.so.0", RTLD_NOW | RTLD_LOCAL);
    if (library)
        mali_get_display = (void *(*)(void *))dlsym(library, "eglGetDisplay");
}

static void initialize_gbm(void)
{
    void *library = dlopen("libgbm.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!library)
        return;

    void *(*create_device)(int) = (void *(*)(int))dlsym(library, "gbm_create_device");
    if (!create_device)
        return;

    int fd = open("/dev/dri/card0", O_RDWR | O_CLOEXEC);
    if (fd < 0)
        return;

    void *device = create_device(fd);
    if (!device) {
        close(fd);
        return;
    }

    // The GBM device and its file descriptor live as long as the web process.
    gbm_display = mali_get_display(device);
}

void *eglGetDisplay(void *native_display)
{
    pthread_once(&egl_once, load_egl);
    if (!mali_get_display)
        return 0;
    if (native_display)
        return mali_get_display(native_display);

    pthread_once(&gbm_once, initialize_gbm);
    return gbm_display ? gbm_display : mali_get_display(0);
}
