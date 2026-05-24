#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/system_properties.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include <android/log.h>

namespace {

thread_local bool g_in_trace;

constexpr const char* kTraceTag = "TB321FU_QSD_TRACE";
constexpr const char* kTracePrefix = "TB321FU_QSD_TRACE";
constexpr const char* kDevTracePath = "/dev/tb321fu_qseecomd_trace.log";
constexpr const char* kPersistTracePath = "/mnt/vendor/persist/kmlog/qseecomd_trace.log";

bool contains(const char* haystack, const char* needle) {
    return haystack != nullptr && strstr(haystack, needle) != nullptr;
}

bool interesting_path(const char* path) {
    return contains(path, "qsee") || contains(path, "QSEE") || contains(path, "smcinvoke") ||
           contains(path, "keymint") || contains(path, "keymaster") ||
           contains(path, "secure") || contains(path, "spu") || contains(path, "tee") ||
           contains(path, "firmware") || contains(path, "dmabuf") || contains(path, "ion") ||
           contains(path, "mink") || contains(path, "listener");
}

bool interesting_text(const void* buf, size_t count) {
    if (buf == nullptr || count == 0) return false;
    const auto* text = static_cast<const char*>(buf);
    const size_t limit = count < 256 ? count : 256;
    for (size_t i = 0; i + 3 < limit; ++i) {
        if (memcmp(text + i, "qsee", 4) == 0 || memcmp(text + i, "QSEE", 4) == 0 ||
            memcmp(text + i, "fail", 4) == 0 || memcmp(text + i, "Fail", 4) == 0 ||
            memcmp(text + i, "erro", 4) == 0 || memcmp(text + i, "Erro", 4) == 0 ||
            memcmp(text + i, "list", 4) == 0 || memcmp(text + i, "serv", 4) == 0) {
            return true;
        }
    }
    return false;
}

bool interesting_prop(const char* name) {
    return contains(name, "qsee") || contains(name, "QSEE") || contains(name, "keymint") ||
           contains(name, "keymaster") || contains(name, "gatekeeper") ||
           contains(name, "crypto") || contains(name, "vendor.sku") ||
           contains(name, "ro.boot.product") || contains(name, "ro.vendor");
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
        int dev_fd = static_cast<int>(syscall(SYS_openat, AT_FDCWD, kDevTracePath,
                                              O_WRONLY | O_APPEND | O_CLOEXEC, 0));
        if (dev_fd >= 0) {
            syscall(SYS_write, dev_fd, line, static_cast<size_t>(len));
            syscall(SYS_fsync, dev_fd);
            syscall(SYS_close, dev_fd);
        }

        int persist_fd = static_cast<int>(syscall(SYS_openat, AT_FDCWD, kPersistTracePath,
                                                  O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC,
                                                  0660));
        if (persist_fd >= 0) {
            syscall(SYS_write, persist_fd, line, static_cast<size_t>(len));
            syscall(SYS_fsync, persist_fd);
            syscall(SYS_close, persist_fd);
        }

        int kmsg_fd = static_cast<int>(
                syscall(SYS_openat, AT_FDCWD, "/dev/kmsg", O_WRONLY | O_CLOEXEC, 0));
        if (kmsg_fd >= 0) {
            syscall(SYS_write, kmsg_fd, line, static_cast<size_t>(len));
            syscall(SYS_close, kmsg_fd);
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

__attribute__((constructor)) static void tb321fu_qseecomd_trace_ctor() {
    trace_log("TB321FU_QSD_TRACE_CTOR");
}

__attribute__((destructor)) static void tb321fu_qseecomd_trace_dtor() {
    trace_log("dtor");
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
    int ret = ((flags & O_CREAT) != 0) ? real_open(pathname, flags, mode)
                                      : real_open(pathname, flags);
    int saved_errno = errno;
    if (interesting_path(pathname)) {
        trace_log("open path=%s flags=0x%x ret=%d errno=%d", pathname, flags, ret, saved_errno);
    }
    errno = saved_errno;
    return ret;
}

extern "C" int __open_2(const char* pathname, int flags) {
    using Fn = int (*)(const char*, int);
    static Fn real_open_2 = real_symbol<Fn>("__open_2");
    int ret = real_open_2(pathname, flags);
    int saved_errno = errno;
    if (interesting_path(pathname)) {
        trace_log("__open_2 path=%s flags=0x%x ret=%d errno=%d", pathname, flags, ret,
                  saved_errno);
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
        trace_log("openat dirfd=%d path=%s flags=0x%x ret=%d errno=%d", dirfd, pathname, flags,
                  ret, saved_errno);
    }
    errno = saved_errno;
    return ret;
}

extern "C" FILE* fopen(const char* pathname, const char* mode) {
    using Fn = FILE* (*)(const char*, const char*);
    static Fn real_fopen = real_symbol<Fn>("fopen");
    FILE* ret = real_fopen(pathname, mode);
    int saved_errno = errno;
    if (interesting_path(pathname)) {
        trace_log("fopen path=%s mode=%s ret=%p errno=%d", pathname, mode ? mode : "(null)", ret,
                  saved_errno);
    }
    errno = saved_errno;
    return ret;
}

extern "C" int fclose(FILE* fp) {
    using Fn = int (*)(FILE*);
    static Fn real_fclose = real_symbol<Fn>("fclose");
    trace_log("fclose fp=%p", fp);
    int ret = real_fclose(fp);
    int saved_errno = errno;
    trace_log("fclose exit fp=%p ret=%d errno=%d", fp, ret, saved_errno);
    errno = saved_errno;
    return ret;
}

extern "C" int access(const char* pathname, int mode) {
    using Fn = int (*)(const char*, int);
    static Fn real_access = real_symbol<Fn>("access");
    int ret = real_access(pathname, mode);
    int saved_errno = errno;
    if (interesting_path(pathname)) {
        trace_log("access path=%s mode=0x%x ret=%d errno=%d", pathname, mode, ret, saved_errno);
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

extern "C" int close(int fd) {
    using Fn = int (*)(int);
    static Fn real_close = real_symbol<Fn>("close");
    char target[256] = {};
    bool have_target = fd_target(fd, target, sizeof(target));
    int ret = real_close(fd);
    int saved_errno = errno;
    if (ret < 0 || (have_target && interesting_path(target))) {
        trace_log("close fd=%d target=%s ret=%d errno=%d", fd, have_target ? target : "?", ret,
                  saved_errno);
    }
    errno = saved_errno;
    return ret;
}

extern "C" int android_fdsan_close_with_tag(int fd, uint64_t tag) {
    using Fn = int (*)(int, uint64_t);
    static Fn real_close_tag = real_symbol<Fn>("android_fdsan_close_with_tag");
    char target[256] = {};
    bool have_target = fd_target(fd, target, sizeof(target));
    int ret = real_close_tag(fd, tag);
    int saved_errno = errno;
    if (ret < 0 || (have_target && interesting_path(target))) {
        trace_log("fdsan_close fd=%d tag=0x%llx target=%s ret=%d errno=%d", fd,
                  static_cast<unsigned long long>(tag), have_target ? target : "?", ret,
                  saved_errno);
    }
    errno = saved_errno;
    return ret;
}

extern "C" int connect(int sockfd, const struct sockaddr* addr, socklen_t addrlen) {
    using Fn = int (*)(int, const struct sockaddr*, socklen_t);
    static Fn real_connect = real_symbol<Fn>("connect");
    int ret = real_connect(sockfd, addr, addrlen);
    int saved_errno = errno;
    trace_log("connect fd=%d family=%d len=%u ret=%d errno=%d", sockfd,
              addr ? addr->sa_family : -1, addrlen, ret, saved_errno);
    errno = saved_errno;
    return ret;
}

extern "C" ssize_t read(int fd, void* buf, size_t count) {
    using Fn = ssize_t (*)(int, void*, size_t);
    static Fn real_read = real_symbol<Fn>("read");
    char target[256] = {};
    bool have_target = fd_target(fd, target, sizeof(target));
    ssize_t ret = real_read(fd, buf, count);
    int saved_errno = errno;
    if (ret < 0 || (have_target && interesting_path(target))) {
        trace_log("read fd=%d target=%s count=%zu ret=%zd errno=%d", fd,
                  have_target ? target : "?", count, ret, saved_errno);
    }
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

extern "C" int property_set(const char* name, const char* value) {
    using Fn = int (*)(const char*, const char*);
    static Fn real_property_set = real_symbol<Fn>("property_set");
    trace_log("property_set name=%s value=%s", name ? name : "(null)", value ? value : "(null)");
    int ret = real_property_set(name, value);
    int saved_errno = errno;
    trace_log("property_set exit name=%s ret=%d errno=%d", name ? name : "(null)", ret,
              saved_errno);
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

extern "C" void abort() {
    trace_log("abort");
    using Fn = void (*)();
    static Fn real_abort = real_symbol<Fn>("abort");
    real_abort();
}

extern "C" void* dlopen(const char* filename, int flags) {
    using Fn = void* (*)(const char*, int);
    static Fn real_dlopen = real_symbol<Fn>("dlopen");
    void* ret = real_dlopen(filename, flags);
    int saved_errno = errno;
    if (interesting_path(filename)) {
        trace_log("dlopen file=%s flags=0x%x ret=%p errno=%d", filename, flags, ret, saved_errno);
    }
    errno = saved_errno;
    return ret;
}

extern "C" int __android_log_print(int prio, const char* tag, const char* fmt, ...) {
    using VPrintFn = int (*)(int, const char*, const char*, va_list);
    static VPrintFn real_vprint = real_symbol<VPrintFn>("__android_log_vprint");

    va_list ap;
    va_start(ap, fmt);
    if (g_in_trace) {
        int ret = real_vprint(prio, tag, fmt, ap);
        va_end(ap);
        return ret;
    }

    char msg[640];
    va_list copy;
    va_copy(copy, ap);
    vsnprintf(msg, sizeof(msg), fmt ? fmt : "(null)", copy);
    va_end(copy);

    trace_log("log prio=%d tag=%s msg=%s", prio, tag ? tag : "(null)", msg);
    int ret = real_vprint(prio, tag, fmt, ap);
    va_end(ap);
    return ret;
}

extern "C" void* android_dlopen_ext(const char* filename, int flags, const void* extinfo) {
    using Fn = void* (*)(const char*, int, const void*);
    static Fn real_dlopen_ext = real_symbol<Fn>("android_dlopen_ext");
    void* ret = real_dlopen_ext(filename, flags, extinfo);
    int saved_errno = errno;
    if (interesting_path(filename)) {
        trace_log("android_dlopen_ext file=%s flags=0x%x ext=%p ret=%p errno=%d", filename, flags,
                  extinfo, ret, saved_errno);
    }
    errno = saved_errno;
    return ret;
}

extern "C" ssize_t write(int fd, const void* buf, size_t count) {
    using Fn = ssize_t (*)(int, const void*, size_t);
    static Fn real_write = real_symbol<Fn>("write");
    ssize_t ret = real_write(fd, buf, count);
    int saved_errno = errno;
    if ((fd <= STDERR_FILENO || ret < 0 || interesting_text(buf, count)) && buf != nullptr) {
        char sample[129] = {};
        size_t n = count < sizeof(sample) - 1 ? count : sizeof(sample) - 1;
        memcpy(sample, buf, n);
        for (size_t i = 0; i < n; ++i) {
            if (sample[i] == '\n' || sample[i] == '\r') sample[i] = ' ';
            if (sample[i] < 0x20 || sample[i] > 0x7e) sample[i] = '.';
        }
        trace_log("write fd=%d count=%zu ret=%zd errno=%d sample=%s", fd, count, ret,
                  saved_errno, sample);
    }
    errno = saved_errno;
    return ret;
}

extern "C" void exit(int status) {
    trace_log("exit status=%d", status);
    using Fn = void (*)(int);
    static Fn real_exit = real_symbol<Fn>("exit");
    real_exit(status);
}

extern "C" void _exit(int status) {
    trace_log("_exit status=%d", status);
    using Fn = void (*)(int);
    static Fn real_exit = real_symbol<Fn>("_exit");
    real_exit(status);
}
