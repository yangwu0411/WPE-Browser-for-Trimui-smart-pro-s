#include <dlfcn.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <string.h>
#include <unistd.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>

#ifndef GL_BGRA_EXT
#define GL_BGRA_EXT 0x80e1
#endif

#define LOAD(handle, function) __typeof__(&function) p_##function = dlsym(handle, #function)
#define REQUIRE(condition) do { if (!(condition)) { fprintf(stderr, "Failed: %s\n", #condition); return 1; } } while (0)

struct heap_allocation {
    uint64_t len;
    uint32_t fd;
    uint32_t fd_flags;
    uint64_t heap_flags;
};

static int allocate_frame(const char *path)
{
    int heap = open(path, O_RDONLY | O_CLOEXEC);
    if (heap < 0)
        return -1;
    struct heap_allocation frame = { .len = 4096, .fd_flags = O_RDWR | O_CLOEXEC };
    int result = ioctl(heap, _IOWR('H', 0, struct heap_allocation), &frame);
    close(heap);
    return result < 0 ? -1 : (int)frame.fd;
}

int main(void)
{
    void *mali = dlopen("libmali.so.0", RTLD_NOW | RTLD_LOCAL);
    void *gbm = dlopen("libgbm.so.1", RTLD_NOW | RTLD_LOCAL);
    REQUIRE(mali && gbm);
    void *(*create_gbm)(int) = dlsym(gbm, "gbm_create_device");
    LOAD(mali, eglGetDisplay);
    LOAD(mali, eglGetProcAddress);
    LOAD(mali, eglInitialize);
    LOAD(mali, eglQueryString);
    LOAD(mali, eglChooseConfig);
    LOAD(mali, eglBindAPI);
    LOAD(mali, eglCreateContext);
    LOAD(mali, eglMakeCurrent);
    LOAD(mali, glGenTextures);
    LOAD(mali, glBindTexture);
    LOAD(mali, glTexImage2D);
    LOAD(mali, glGenFramebuffers);
    LOAD(mali, glBindFramebuffer);
    LOAD(mali, glFramebufferTexture2D);
    LOAD(mali, glCheckFramebufferStatus);
    LOAD(mali, glClearColor);
    LOAD(mali, glClear);
    LOAD(mali, glReadPixels);
    LOAD(mali, glGetError);
    LOAD(mali, glGetString);
    LOAD(mali, glFinish);
    REQUIRE(create_gbm && p_eglGetDisplay && p_eglInitialize && p_eglQueryString &&
            p_eglChooseConfig && p_eglBindAPI && p_eglCreateContext && p_eglMakeCurrent && p_eglGetProcAddress);
    REQUIRE(p_glGenTextures && p_glBindTexture && p_glTexImage2D && p_glGenFramebuffers &&
            p_glBindFramebuffer && p_glFramebufferTexture2D && p_glCheckFramebufferStatus &&
            p_glClearColor && p_glClear && p_glReadPixels && p_glGetError && p_glGetString && p_glFinish);

    int fd = open("/dev/dri/card0", O_RDWR | O_CLOEXEC);
    REQUIRE(fd >= 0);
    void *device = create_gbm(fd);
    REQUIRE(device);
    EGLDisplay display = p_eglGetDisplay((EGLNativeDisplayType)device);
    REQUIRE(display != EGL_NO_DISPLAY && p_eglInitialize(display, NULL, NULL));
    const char *extensions = p_eglQueryString(display, EGL_EXTENSIONS);
    REQUIRE(extensions);
    printf("EGL surfaceless=%d dma_buf_import=%d dma_buf_export=%d\n",
           strstr(extensions, "EGL_KHR_surfaceless_context") != NULL,
           strstr(extensions, "EGL_EXT_image_dma_buf_import") != NULL,
           strstr(extensions, "EGL_MESA_image_dma_buf_export") != NULL);
    REQUIRE(p_eglBindAPI(EGL_OPENGL_ES_API));
    const EGLint request[] = { EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_NONE };
    const EGLint attributes[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
    EGLConfig config;
    EGLint count;
    REQUIRE(p_eglChooseConfig(display, request, &config, 1, &count) && count == 1);
    EGLContext context = p_eglCreateContext(display, config, EGL_NO_CONTEXT, attributes);
    REQUIRE(context != EGL_NO_CONTEXT);
    REQUIRE(p_eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, context));
    printf("Renderer: %s\n", p_glGetString(GL_RENDERER));

    GLuint framebuffer, texture;
    p_glGenTextures(1, &texture);
    p_glBindTexture(GL_TEXTURE_2D, texture);
    p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 32, 32, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    p_glGenFramebuffers(1, &framebuffer);
    p_glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    REQUIRE(p_glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
    p_glClearColor(1, 0.25f, 0, 1);
    p_glClear(GL_COLOR_BUFFER_BIT);
    REQUIRE(p_glGetError() == GL_NO_ERROR);

    unsigned char rgba[4] = {0}, bgra[4] = {0};
    p_glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    GLenum rgba_error = p_glGetError();
    p_glReadPixels(0, 0, 1, 1, GL_BGRA_EXT, GL_UNSIGNED_BYTE, bgra);
    GLenum bgra_error = p_glGetError();
    printf("RGBA error=0x%x pixel=%u,%u,%u,%u\n", rgba_error, rgba[0], rgba[1], rgba[2], rgba[3]);
    printf("BGRA error=0x%x pixel=%u,%u,%u,%u\n", bgra_error, bgra[0], bgra[1], bgra[2], bgra[3]);
    REQUIRE(rgba_error == GL_NO_ERROR && rgba[0] == 255 && rgba[2] == 0 && rgba[3] == 255);

    PFNEGLCREATEIMAGEKHRPROC create_image = (PFNEGLCREATEIMAGEKHRPROC)p_eglGetProcAddress("eglCreateImageKHR");
    PFNEGLDESTROYIMAGEKHRPROC destroy_image = (PFNEGLDESTROYIMAGEKHRPROC)p_eglGetProcAddress("eglDestroyImageKHR");
    PFNGLEGLIMAGETARGETTEXTURE2DOESPROC bind_image =
        (PFNGLEGLIMAGETARGETTEXTURE2DOESPROC)p_eglGetProcAddress("glEGLImageTargetTexture2DOES");
    REQUIRE(create_image && destroy_image && bind_image);
    const char *heaps[] = { "/dev/dma_heap/system", "/dev/dma_heap/reserved" };
    int passed = 0;
    for (unsigned i = 0; i < sizeof(heaps) / sizeof(heaps[0]); ++i) {
        int buffer = allocate_frame(heaps[i]);
        if (buffer < 0) {
            printf("%s allocation unavailable\n", heaps[i]);
            continue;
        }
        const EGLint dma[] = { EGL_WIDTH, 32, EGL_HEIGHT, 32, EGL_LINUX_DRM_FOURCC_EXT, 0x34325241,
                              EGL_DMA_BUF_PLANE0_FD_EXT, buffer, EGL_DMA_BUF_PLANE0_OFFSET_EXT, 0,
                              EGL_DMA_BUF_PLANE0_PITCH_EXT, 128, EGL_NONE };
        EGLImageKHR image = create_image(display, EGL_NO_CONTEXT, EGL_LINUX_DMA_BUF_EXT, NULL, dma);
        if (image == EGL_NO_IMAGE_KHR) {
            printf("%s import failed\n", heaps[i]);
            close(buffer);
            continue;
        }
        p_glBindTexture(GL_TEXTURE_2D, texture);
        bind_image(GL_TEXTURE_2D, image);
        p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
        const GLenum framebuffer_status = p_glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (framebuffer_status == GL_FRAMEBUFFER_COMPLETE)
            p_glClear(GL_COLOR_BUFFER_BIT);
        p_glFinish();
        const GLenum write_error = p_glGetError();

        EGLContext consumer = p_eglCreateContext(display, config, EGL_NO_CONTEXT, attributes);
        int matched = 0;
        if (consumer != EGL_NO_CONTEXT && p_eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, consumer)) {
            EGLImageKHR consumer_image = create_image(display, EGL_NO_CONTEXT, EGL_LINUX_DMA_BUF_EXT, NULL, dma);
            if (consumer_image != EGL_NO_IMAGE_KHR) {
                GLuint consumer_texture, consumer_fbo;
                p_glGenTextures(1, &consumer_texture);
                p_glBindTexture(GL_TEXTURE_2D, consumer_texture);
                bind_image(GL_TEXTURE_2D, consumer_image);
                p_glGenFramebuffers(1, &consumer_fbo);
                p_glBindFramebuffer(GL_FRAMEBUFFER, consumer_fbo);
                p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, consumer_texture, 0);
                if (p_glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
                    unsigned char pixel[4] = {0};
                    p_glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
                    matched = p_glGetError() == GL_NO_ERROR && pixel[0] == 255 &&
                              pixel[1] >= 63 && pixel[1] <= 65 && pixel[2] == 0 && pixel[3] == 255;
                }
                destroy_image(display, consumer_image);
            }
        }
        REQUIRE(p_eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, context));
        destroy_image(display, image);
        close(buffer);
        printf("%s producer_fbo=0x%x write_error=0x%x independent_context_pixel=%s\n",
               heaps[i], framebuffer_status, write_error, matched ? "correct" : "incorrect");
        passed |= matched;
    }
    return passed ? 0 : 1;
}
