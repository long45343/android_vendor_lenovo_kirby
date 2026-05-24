#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/system_properties.h>
#include <time.h>
#include <unistd.h>

#include <android/log.h>

namespace {

thread_local bool g_in_trace;

#ifdef TB321FU_TRACE_DISPLAY
static constexpr const char* kTraceTag = "TB321FU_HWCTRACE";
static constexpr const char* kTracePrefix = "TB321FU_HWCTRACE";
static constexpr const char* kDevTracePath = "/dev/tb321fu_hwctrace.log";
static constexpr const char* kPersistTracePath = "/mnt/vendor/persist/kmlog/hwcomposer_trace.log";
#else
static constexpr const char* kTraceTag = "TB321FU_KMTRACE";
static constexpr const char* kTracePrefix = "TB321FU_KMTRACE";
static constexpr const char* kDevTracePath = "/dev/tb321fu_kmtrace.log";
static constexpr const char* kPersistTracePath = "/mnt/vendor/persist/kmlog/keymint_trace.log";
#endif

bool contains(const char* haystack, const char* needle) {
    return haystack != nullptr && strstr(haystack, needle) != nullptr;
}

bool interesting_path(const char* path) {
#ifdef TB321FU_TRACE_DISPLAY
    return contains(path, "graphics") || contains(path, "display") || contains(path, "Display") ||
           contains(path, "composer") || contains(path, "Composer") || contains(path, "gralloc") ||
           contains(path, "mapper") || contains(path, "drm") || contains(path, "dri") ||
           contains(path, "kgsl") || contains(path, "fb") || contains(path, "sync") ||
           contains(path, "dmabuf") || contains(path, "ion") || contains(path, "msm_drm") ||
           contains(path, "/sys/class/graphics") || contains(path, "/sys/class/drm") ||
           contains(path, "/dev/dri") || contains(path, "/dev/kgsl");
#else
    return contains(path, "qsee") || contains(path, "QSEE") || contains(path, "smcinvoke") ||
           contains(path, "keymint") || contains(path, "keymaster") || contains(path, "secure") ||
           contains(path, "spu") || contains(path, "tee") || contains(path, "firmware") ||
           contains(path, "dmabuf") || contains(path, "ion");
#endif
}

bool interesting_prop(const char* name) {
#ifdef TB321FU_TRACE_DISPLAY
    return contains(name, "display") || contains(name, "Display") || contains(name, "graphics") ||
           contains(name, "gralloc") || contains(name, "composer") || contains(name, "hwc") ||
           contains(name, "sf.") || contains(name, "surface_flinger") ||
           contains(name, "debug.sf") || contains(name, "vendor.display") ||
           contains(name, "vendor.qti.hardware.display");
#else
    return contains(name, "ro.vendor.km") || contains(name, "ro.build.version") ||
           contains(name, "ro.vendor.build.security") || contains(name, "keymint") ||
           contains(name, "keymaster") || contains(name, "gatekeeper") || contains(name, "crypto");
#endif
}

void trace_log(const char* fmt, ...) {
    if (g_in_trace) return;
    g_in_trace = true;

    char body[768];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(body, sizeof(body), fmt, ap);
    va_end(ap);

    char line[896];
    int len = snprintf(line, sizeof(line), "%s[%d]: %s\n", kTracePrefix, getpid(), body);
    __android_log_print(ANDROID_LOG_ERROR, kTraceTag, "[%d] %s", getpid(), body);
    if (len > 0) {
        int dev_fd = static_cast<int>(syscall(SYS_openat, AT_FDCWD,
                                              kDevTracePath, O_WRONLY | O_APPEND | O_CLOEXEC, 0));
        if (dev_fd >= 0) {
            syscall(SYS_write, dev_fd, line, static_cast<size_t>(len));
            syscall(SYS_close, dev_fd);
        }

        int trace_fd = static_cast<int>(syscall(SYS_openat, AT_FDCWD,
                                                kPersistTracePath,
                                                O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0660));
        if (trace_fd >= 0) {
            syscall(SYS_write, trace_fd, line, static_cast<size_t>(len));
            syscall(SYS_close, trace_fd);
        }

        int fd = static_cast<int>(syscall(SYS_openat, AT_FDCWD, "/dev/kmsg",
                                         O_WRONLY | O_CLOEXEC, 0));
        if (fd >= 0) {
            syscall(SYS_write, fd, line, static_cast<size_t>(len));
            syscall(SYS_close, fd);
        }
    }

    g_in_trace = false;
}

template <typename T>
T real_symbol(const char* name) {
    return reinterpret_cast<T>(dlsym(RTLD_NEXT, name));
}

bool fd_target(int fd, char* out, size_t out_size) {
    char link[64];
    snprintf(link, sizeof(link), "/proc/self/fd/%d", fd);
    ssize_t n = static_cast<ssize_t>(
            syscall(SYS_readlinkat, AT_FDCWD, link, out, out_size - 1));
    if (n < 0) return false;
    out[n] = '\0';
    return true;
}

}  // namespace

__attribute__((constructor)) static void tb321fu_keymint_trace_ctor() {
    trace_log("ctor");
}

extern "C" int open(const char* pathname, int flags, ...) {
    mode_t mode = 0;
    if ((flags & O_CREAT) != 0) {
        va_list ap;
        va_start(ap, flags);
        mode = static_cast<mode_t>(va_arg(ap, int));
        va_end(ap);
    }

    using Fn = int (*)(const char*, int, ...);
    static Fn real_open = real_symbol<Fn>("open");
    int ret = ((flags & O_CREAT) != 0) ? real_open(pathname, flags, mode) : real_open(pathname, flags);
    int saved_errno = errno;
    if (interesting_path(pathname)) {
        trace_log("open path=%s flags=0x%x ret=%d errno=%d", pathname, flags, ret, saved_errno);
    }
    errno = saved_errno;
    return ret;
}

extern "C" int openat(int dirfd, const char* pathname, int flags, ...) {
    mode_t mode = 0;
    if ((flags & O_CREAT) != 0) {
        va_list ap;
        va_start(ap, flags);
        mode = static_cast<mode_t>(va_arg(ap, int));
        va_end(ap);
    }

    using Fn = int (*)(int, const char*, int, ...);
    static Fn real_openat = real_symbol<Fn>("openat");
    int ret = ((flags & O_CREAT) != 0) ? real_openat(dirfd, pathname, flags, mode)
                                      : real_openat(dirfd, pathname, flags);
    int saved_errno = errno;
    if (interesting_path(pathname)) {
        trace_log("openat dirfd=%d path=%s flags=0x%x ret=%d errno=%d", dirfd, pathname, flags, ret,
                  saved_errno);
    }
    errno = saved_errno;
    return ret;
}

extern "C" int ioctl(int fd, int request, ...) {
    void* arg = nullptr;
    va_list ap;
    va_start(ap, request);
    arg = va_arg(ap, void*);
    va_end(ap);

    using Fn = int (*)(int, int, void*);
    static Fn real_ioctl = real_symbol<Fn>("ioctl");
    int ret = real_ioctl(fd, request, arg);
    int saved_errno = errno;

    char target[256] = {};
    bool have_target = fd_target(fd, target, sizeof(target));
    if (ret < 0 || (have_target && interesting_path(target))) {
        trace_log("ioctl fd=%d target=%s req=0x%x ret=%d errno=%d", fd,
                  have_target ? target : "?", request, ret, saved_errno);
    }
    errno = saved_errno;
    return ret;
}

extern "C" int connect(int sockfd, const struct sockaddr* addr, socklen_t addrlen) {
    using Fn = int (*)(int, const struct sockaddr*, socklen_t);
    static Fn real_connect = real_symbol<Fn>("connect");
    int ret = real_connect(sockfd, addr, addrlen);
    int saved_errno = errno;
    trace_log("connect fd=%d family=%d len=%u ret=%d errno=%d", sockfd, addr ? addr->sa_family : -1,
              addrlen, ret, saved_errno);
    errno = saved_errno;
    return ret;
}

extern "C" int __system_property_get(const char* name, char* value) {
    using Fn = int (*)(const char*, char*);
    static Fn real_get = real_symbol<Fn>("__system_property_get");
    int ret = real_get(name, value);
    int saved_errno = errno;
    if (interesting_prop(name)) {
        trace_log("property_get name=%s ret=%d value=%s errno=%d", name, ret,
                  (ret > 0 && value != nullptr) ? value : "", saved_errno);
    }
    errno = saved_errno;
    return ret;
}

extern "C" int32_t AServiceManager_addService(void* binder, const char* instance) {
    using Fn = int32_t (*)(void*, const char*);
    static Fn real_add = real_symbol<Fn>("AServiceManager_addService");
    trace_log("AServiceManager_addService enter instance=%s binder=%p", instance ? instance : "(null)",
              binder);
    int32_t ret = real_add(binder, instance);
    int saved_errno = errno;
    trace_log("AServiceManager_addService exit instance=%s ret=%d errno=%d",
              instance ? instance : "(null)", ret, saved_errno);
    errno = saved_errno;
    return ret;
}

extern "C" int32_t AServiceManager_addServiceWithFlags(void* binder, const char* instance,
                                                       uint32_t flags) {
    using Fn = int32_t (*)(void*, const char*, uint32_t);
    static Fn real_add = real_symbol<Fn>("AServiceManager_addServiceWithFlags");
    trace_log("AServiceManager_addServiceWithFlags enter instance=%s flags=0x%x binder=%p",
              instance ? instance : "(null)", flags, binder);
    int32_t ret = real_add(binder, instance, flags);
    int saved_errno = errno;
    trace_log("AServiceManager_addServiceWithFlags exit instance=%s ret=%d errno=%d",
              instance ? instance : "(null)", ret, saved_errno);
    errno = saved_errno;
    return ret;
}

extern "C" int32_t AServiceManager_registerLazyService(void* binder, const char* instance) {
    using Fn = int32_t (*)(void*, const char*);
    static Fn real_register = real_symbol<Fn>("AServiceManager_registerLazyService");
    trace_log("AServiceManager_registerLazyService enter instance=%s binder=%p",
              instance ? instance : "(null)", binder);
    int32_t ret = real_register(binder, instance);
    int saved_errno = errno;
    trace_log("AServiceManager_registerLazyService exit instance=%s ret=%d errno=%d",
              instance ? instance : "(null)", ret, saved_errno);
    errno = saved_errno;
    return ret;
}

extern "C" const prop_info* __system_property_find(const char* name) {
    using Fn = const prop_info* (*)(const char*);
    static Fn real_find = real_symbol<Fn>("__system_property_find");
    const prop_info* ret = real_find(name);
    if (interesting_prop(name)) {
        trace_log("property_find name=%s ret=%p", name, ret);
    }
    return ret;
}

extern "C" uint32_t __system_property_serial(const prop_info* pi) {
    using Fn = uint32_t (*)(const prop_info*);
    static Fn real_serial = real_symbol<Fn>("__system_property_serial");
    uint32_t ret = real_serial(pi);
    trace_log("property_serial pi=%p ret=%u", pi, ret);
    return ret;
}

extern "C" bool __system_property_wait(const prop_info* pi, uint32_t old_serial,
                                       uint32_t* new_serial_ptr,
                                       const struct timespec* relative_timeout) {
    using Fn = bool (*)(const prop_info*, uint32_t, uint32_t*, const struct timespec*);
    static Fn real_wait = real_symbol<Fn>("__system_property_wait");
    trace_log("property_wait enter pi=%p old=%u timeout=%lld.%09ld", pi, old_serial,
              relative_timeout ? static_cast<long long>(relative_timeout->tv_sec) : -1,
              relative_timeout ? relative_timeout->tv_nsec : -1L);
    bool ret = real_wait(pi, old_serial, new_serial_ptr, relative_timeout);
    int saved_errno = errno;
    trace_log("property_wait exit pi=%p ret=%d new=%u errno=%d", pi, ret,
              new_serial_ptr ? *new_serial_ptr : 0, saved_errno);
    errno = saved_errno;
    return ret;
}

extern "C" int poll(struct pollfd* fds, nfds_t nfds, int timeout) {
    using Fn = int (*)(struct pollfd*, nfds_t, int);
    static Fn real_poll = real_symbol<Fn>("poll");
    trace_log("poll enter nfds=%zu timeout=%d", static_cast<size_t>(nfds), timeout);
    int ret = real_poll(fds, nfds, timeout);
    int saved_errno = errno;
    trace_log("poll exit ret=%d errno=%d", ret, saved_errno);
    errno = saved_errno;
    return ret;
}

extern "C" int ppoll(struct pollfd* fds, nfds_t nfds, const struct timespec* timeout_ts,
                     const sigset_t* sigmask) {
    using Fn = int (*)(struct pollfd*, nfds_t, const struct timespec*, const sigset_t*);
    static Fn real_ppoll = real_symbol<Fn>("ppoll");
    trace_log("ppoll enter nfds=%zu timeout=%lld.%09ld", static_cast<size_t>(nfds),
              timeout_ts ? static_cast<long long>(timeout_ts->tv_sec) : -1,
              timeout_ts ? timeout_ts->tv_nsec : -1L);
    int ret = real_ppoll(fds, nfds, timeout_ts, sigmask);
    int saved_errno = errno;
    trace_log("ppoll exit ret=%d errno=%d", ret, saved_errno);
    errno = saved_errno;
    return ret;
}

extern "C" int epoll_wait(int epfd, struct epoll_event* events, int maxevents, int timeout) {
    using Fn = int (*)(int, struct epoll_event*, int, int);
    static Fn real_epoll_wait = real_symbol<Fn>("epoll_wait");
    trace_log("epoll_wait enter epfd=%d maxevents=%d timeout=%d", epfd, maxevents, timeout);
    int ret = real_epoll_wait(epfd, events, maxevents, timeout);
    int saved_errno = errno;
    trace_log("epoll_wait exit ret=%d errno=%d", ret, saved_errno);
    errno = saved_errno;
    return ret;
}

extern "C" int epoll_pwait(int epfd, struct epoll_event* events, int maxevents, int timeout,
                           const sigset_t* sigmask) {
    using Fn = int (*)(int, struct epoll_event*, int, int, const sigset_t*);
    static Fn real_epoll_pwait = real_symbol<Fn>("epoll_pwait");
    trace_log("epoll_pwait enter epfd=%d maxevents=%d timeout=%d", epfd, maxevents, timeout);
    int ret = real_epoll_pwait(epfd, events, maxevents, timeout, sigmask);
    int saved_errno = errno;
    trace_log("epoll_pwait exit ret=%d errno=%d", ret, saved_errno);
    errno = saved_errno;
    return ret;
}

extern "C" int pthread_create(pthread_t* thread, const pthread_attr_t* attr,
                              void* (*start_routine)(void*), void* arg) {
    using Fn = int (*)(pthread_t*, const pthread_attr_t*, void* (*)(void*), void*);
    static Fn real_create = real_symbol<Fn>("pthread_create");
    trace_log("pthread_create enter start=%p arg=%p", reinterpret_cast<void*>(start_routine), arg);
    int ret = real_create(thread, attr, start_routine, arg);
    trace_log("pthread_create exit ret=%d thread=%llu", ret,
              thread ? static_cast<unsigned long long>(*thread) : 0ULL);
    return ret;
}

extern "C" int pthread_join(pthread_t thread, void** retval) {
    using Fn = int (*)(pthread_t, void**);
    static Fn real_join = real_symbol<Fn>("pthread_join");
    trace_log("pthread_join enter thread=%llu", static_cast<unsigned long long>(thread));
    int ret = real_join(thread, retval);
    trace_log("pthread_join exit ret=%d retval=%p", ret, retval ? *retval : nullptr);
    return ret;
}

extern "C" void* AIBinder_new(const void* clazz, void* args) {
    using Fn = void* (*)(const void*, void*);
    static Fn real_new = real_symbol<Fn>("AIBinder_new");
    trace_log("AIBinder_new enter class=%p args=%p", clazz, args);
    void* ret = real_new(clazz, args);
    trace_log("AIBinder_new exit ret=%p", ret);
    return ret;
}

extern "C" void* AServiceManager_tryGetService(const char* instance) {
    using Fn = void* (*)(const char*);
    static Fn real_try = real_symbol<Fn>("AServiceManager_tryGetService");
    trace_log("AServiceManager_tryGetService enter instance=%s", instance ? instance : "(null)");
    void* ret = real_try(instance);
    trace_log("AServiceManager_tryGetService exit instance=%s ret=%p", instance ? instance : "(null)",
              ret);
    return ret;
}

extern "C" void* AServiceManager_waitForService(const char* instance) {
    using Fn = void* (*)(const char*);
    static Fn real_wait = real_symbol<Fn>("AServiceManager_waitForService");
    trace_log("AServiceManager_waitForService enter instance=%s", instance ? instance : "(null)");
    void* ret = real_wait(instance);
    trace_log("AServiceManager_waitForService exit instance=%s ret=%p", instance ? instance : "(null)",
              ret);
    return ret;
}

extern "C" void exit(int status) {
    using Fn = void (*)(int);
    static Fn real_exit = real_symbol<Fn>("exit");
    trace_log("exit status=%d", status);
    real_exit(status);
    __builtin_unreachable();
}

extern "C" void _exit(int status) {
    using Fn = void (*)(int);
    static Fn real_exit = real_symbol<Fn>("_exit");
    trace_log("_exit status=%d", status);
    real_exit(status);
    __builtin_unreachable();
}

extern "C" void abort() {
    using Fn = void (*)();
    static Fn real_abort = real_symbol<Fn>("abort");
    trace_log("abort");
    real_abort();
    __builtin_unreachable();
}

extern "C" void __cxa_throw(void* thrown_exception, void* tinfo, void (*dest)(void*)) {
    using Fn = void (*)(void*, void*, void (*)(void*));
    static Fn real_throw = real_symbol<Fn>("__cxa_throw");
    trace_log("__cxa_throw exception=%p type=%p dest=%p", thrown_exception, tinfo,
              reinterpret_cast<void*>(dest));
    real_throw(thrown_exception, tinfo, dest);
    __builtin_unreachable();
}

extern "C" void ABinderProcess_startThreadPool() {
    using Fn = void (*)();
    static Fn real_start = real_symbol<Fn>("ABinderProcess_startThreadPool");
    trace_log("ABinderProcess_startThreadPool");
    real_start();
}

extern "C" void ABinderProcess_joinThreadPool() {
    using Fn = void (*)();
    static Fn real_join = real_symbol<Fn>("ABinderProcess_joinThreadPool");
    trace_log("ABinderProcess_joinThreadPool enter");
    real_join();
    trace_log("ABinderProcess_joinThreadPool return");
}
