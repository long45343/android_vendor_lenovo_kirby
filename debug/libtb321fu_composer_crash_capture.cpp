#include <errno.h>
#include <android/log.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/stat.h>
#include <sys/system_properties.h>
#include <sys/types.h>
#include <ucontext.h>
#include <unistd.h>
#include <xf86drm.h>
#include <xf86drmMode.h>

namespace {

static constexpr const char* kTracePath = "/metadata/tb321fu_composer_signal/composer_signal.txt";
static constexpr const char* kPrefix = "TB321FU_HWC_SIGNAL";
static constexpr const char* kDrmPrefix = "TB321FU_DRM";
static constexpr const char* kSdmPrefix = "TB321FU_SDM";
static constexpr int kMaxAtomicCommitLogs = 80;
static constexpr int kMaxAtomicAddPropertyLogs = 240;
static constexpr int kMaxAddFb2Logs = 240;
static constexpr int kTrackedAtomicReqs = 64;
static constexpr int kTrackedPrimeHandles = 128;
static constexpr int kMaxSdmTraceLogs = 20000;
static constexpr int kMaxForceFullPrepareCalls = 4096;
static constexpr int kSdmErrorNone = 0;
static constexpr int kSdmErrorNotValidated = 17;

int g_trace_fd = -1;
int g_kmsg_fd = -1;
int g_maps_fd = -1;
volatile sig_atomic_t g_handling_signal = 0;
volatile int g_drm_commit_seen = 0;
volatile int g_drm_add_property_seen = 0;
volatile int g_drm_addfb2_seen = 0;
volatile int g_atomic_req_lock = 0;
volatile int g_prime_handle_lock = 0;
volatile int g_sdm_trace_seen = 0;
volatile int g_force_full_prepare_seen = 0;
struct sigaction g_old_segv = {};
struct sigaction g_old_bus = {};
struct sigaction g_old_ill = {};
struct sigaction g_old_abrt = {};

struct AtomicReqTrace {
    const void* req;
    int property_count;
};

struct PrimeHandleTrace {
    int drm_fd;
    uint32_t handle;
    int prime_fd;
    long long stat_size;
    long long seek_size;
};

AtomicReqTrace g_atomic_reqs[kTrackedAtomicReqs] = {};
PrimeHandleTrace g_prime_handles[kTrackedPrimeHandles] = {};

void append_char(char* buf, size_t size, size_t* pos, char c) {
    if (*pos + 1 < size) {
        buf[*pos] = c;
        ++*pos;
    }
}

void append_str(char* buf, size_t size, size_t* pos, const char* s) {
    while (*s != '\0') {
        append_char(buf, size, pos, *s++);
    }
}

void append_dec(char* buf, size_t size, size_t* pos, long long value) {
    if (value < 0) {
        append_char(buf, size, pos, '-');
        value = -value;
    }
    char tmp[24];
    size_t n = 0;
    do {
        tmp[n++] = static_cast<char>('0' + (value % 10));
        value /= 10;
    } while (value != 0 && n < sizeof(tmp));
    while (n > 0) {
        append_char(buf, size, pos, tmp[--n]);
    }
}

void append_hex(char* buf, size_t size, size_t* pos, uint64_t value) {
    static constexpr char kHex[] = "0123456789abcdef";
    append_str(buf, size, pos, "0x");
    bool started = false;
    for (int shift = 60; shift >= 0; shift -= 4) {
        uint8_t nibble = static_cast<uint8_t>((value >> shift) & 0xf);
        if (nibble != 0 || started || shift == 0) {
            append_char(buf, size, pos, kHex[nibble]);
            started = true;
        }
    }
}

uint64_t context_pc(void* context) {
#if defined(__aarch64__)
    return context != nullptr ? reinterpret_cast<ucontext_t*>(context)->uc_mcontext.pc : 0;
#else
    (void)context;
    return 0;
#endif
}

uint64_t context_lr(void* context) {
#if defined(__aarch64__)
    return context != nullptr ? reinterpret_cast<ucontext_t*>(context)->uc_mcontext.regs[30] : 0;
#else
    (void)context;
    return 0;
#endif
}

uint64_t context_sp(void* context) {
#if defined(__aarch64__)
    return context != nullptr ? reinterpret_cast<ucontext_t*>(context)->uc_mcontext.sp : 0;
#else
    (void)context;
    return 0;
#endif
}

void write_line(const char* line, size_t len) {
    if (g_trace_fd >= 0) {
        syscall(SYS_write, g_trace_fd, line, len);
    }
    if (g_kmsg_fd >= 0) {
        syscall(SYS_write, g_kmsg_fd, line, len);
    }
}

int property_enabled_state(const char* name) {
    char value[PROP_VALUE_MAX] = {};
    if (__system_property_get(name, value) <= 0) {
        return -1;
    }
    return (value[0] == '1' || value[0] == 'y' || value[0] == 'Y' ||
            value[0] == 't' || value[0] == 'T') ? 1 : 0;
}

bool drm_trace_enabled() {
    int debug_state = property_enabled_state("debug.tb321fu.drm_trace");
    if (debug_state >= 0) {
        return debug_state == 1;
    }

    int persist_state = property_enabled_state("persist.vendor.tb321fu.drm_trace");
    if (persist_state >= 0) {
        return persist_state == 1;
    }

    return false;
}

bool force_full_prepare_enabled() {
    int debug_state = property_enabled_state("debug.tb321fu.force_full_prepare");
    if (debug_state >= 0) {
        return debug_state == 1;
    }

    int persist_state = property_enabled_state("persist.vendor.tb321fu.force_full_prepare");
    if (persist_state >= 0) {
        return persist_state == 1;
    }

    return false;
}

void emit_drm_trace(const char* fmt, ...) {
    char line[512];
    int prefix_len = snprintf(line, sizeof(line), "%s ", kDrmPrefix);
    if (prefix_len < 0 || prefix_len >= static_cast<int>(sizeof(line))) {
        return;
    }

    va_list ap;
    va_start(ap, fmt);
    int msg_len = vsnprintf(line + prefix_len, sizeof(line) - prefix_len, fmt, ap);
    va_end(ap);
    if (msg_len < 0) {
        return;
    }

    size_t len = strnlen(line, sizeof(line) - 1);
    if (len + 1 < sizeof(line)) {
        line[len++] = '\n';
        line[len] = '\0';
    }
    write_line(line, len);

    if (len > 0 && line[len - 1] == '\n') {
        line[len - 1] = '\0';
    }
    __android_log_write(ANDROID_LOG_INFO, kDrmPrefix, line);
}

void emit_sdm_trace(const char* fmt, ...) {
    char line[512];
    int prefix_len = snprintf(line, sizeof(line), "%s ", kSdmPrefix);
    if (prefix_len < 0 || prefix_len >= static_cast<int>(sizeof(line))) {
        return;
    }

    va_list ap;
    va_start(ap, fmt);
    int msg_len = vsnprintf(line + prefix_len, sizeof(line) - prefix_len, fmt, ap);
    va_end(ap);
    if (msg_len < 0) {
        return;
    }

    size_t len = strnlen(line, sizeof(line) - 1);
    if (len + 1 < sizeof(line)) {
        line[len++] = '\n';
        line[len] = '\0';
    }
    write_line(line, len);

    if (len > 0 && line[len - 1] == '\n') {
        line[len - 1] = '\0';
    }
    __android_log_write(ANDROID_LOG_INFO, kSdmPrefix, line);
}

bool next_sdm_trace(int* seq_out) {
    int seq = __sync_add_and_fetch(&g_sdm_trace_seen, 1);
    if (seq_out != nullptr) {
        *seq_out = seq;
    }
    return drm_trace_enabled() && seq <= kMaxSdmTraceLogs;
}

using SdmLayerStackFn = int (*)(void*, void*);
using SdmBoolFn = bool (*)(void*);
using SdmBoolLayerStackFn = bool (*)(void*, void*);
using SdmCompLayerStackFn = int (*)(void*, void*, void*);
using SdmCompVoidLayerStackFn = void (*)(void*, void*, void*);
using SdmCompContextFn = int (*)(void*, void*);
using SdmCompNeedsValidateFn = void (*)(void*, void*, bool*);
using SdmClientTargetSupportFn = int (*)(void*, uint32_t, uint32_t, int, const void*);
using SdmNoArgIntFn = int (*)(void*);

int call_sdm_layer_stack(const char* name, SdmLayerStackFn real_fn, void* self, void* layer_stack) {
    int seq = 0;
    bool should_log = next_sdm_trace(&seq);
    if (should_log) {
        emit_sdm_trace("%s_entry seq=%d self=%p stack=%p", name, seq, self, layer_stack);
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        if (should_log) {
            emit_sdm_trace("%s_missing seq=%d errno=%d", name, seq, errno);
        }
        return 1;
    }

    int ret = real_fn(self, layer_stack);
    int saved_errno = errno;
    if (should_log) {
        emit_sdm_trace("%s_result seq=%d ret=%d errno=%d self=%p stack=%p",
                       name, seq, ret, saved_errno, self, layer_stack);
    }
    errno = saved_errno;
    return ret;
}

bool call_sdm_bool(const char* name, SdmBoolFn real_fn, void* self) {
    int seq = 0;
    bool should_log = next_sdm_trace(&seq);
    if (should_log) {
        emit_sdm_trace("%s_entry seq=%d self=%p", name, seq, self);
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        if (should_log) {
            emit_sdm_trace("%s_missing seq=%d errno=%d", name, seq, errno);
        }
        return false;
    }

    bool ret = real_fn(self);
    int saved_errno = errno;
    if (should_log) {
        emit_sdm_trace("%s_result seq=%d ret=%d errno=%d self=%p",
                       name, seq, ret ? 1 : 0, saved_errno, self);
    }
    errno = saved_errno;
    return ret;
}

bool call_sdm_bool_layer_stack(const char* name, SdmBoolLayerStackFn real_fn,
                               void* self, void* layer_stack) {
    int seq = 0;
    bool should_log = next_sdm_trace(&seq);
    if (should_log) {
        emit_sdm_trace("%s_entry seq=%d self=%p stack=%p", name, seq, self, layer_stack);
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        if (should_log) {
            emit_sdm_trace("%s_missing seq=%d errno=%d", name, seq, errno);
        }
        return false;
    }

    bool ret = real_fn(self, layer_stack);
    int saved_errno = errno;
    if (should_log) {
        emit_sdm_trace("%s_result seq=%d ret=%d errno=%d self=%p stack=%p",
                       name, seq, ret ? 1 : 0, saved_errno, self, layer_stack);
    }
    errno = saved_errno;
    return ret;
}

int call_sdm_comp_layer_stack(const char* name, SdmCompLayerStackFn real_fn, void* self,
                              void* display_ctx, void* disp_layer_stack) {
    int seq = 0;
    bool should_log = next_sdm_trace(&seq);
    if (should_log) {
        emit_sdm_trace("%s_entry seq=%d self=%p display_ctx=%p stack=%p", name, seq, self,
                       display_ctx, disp_layer_stack);
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        if (should_log) {
            emit_sdm_trace("%s_missing seq=%d errno=%d", name, seq, errno);
        }
        return 1;
    }

    int ret = real_fn(self, display_ctx, disp_layer_stack);
    int saved_errno = errno;
    if (should_log || ret != 0) {
        emit_sdm_trace("%s_result seq=%d ret=%d errno=%d self=%p display_ctx=%p stack=%p",
                       name, seq, ret, saved_errno, self, display_ctx, disp_layer_stack);
    }
    errno = saved_errno;
    return ret;
}

void call_sdm_comp_void_layer_stack(const char* name, SdmCompVoidLayerStackFn real_fn, void* self,
                                    void* display_ctx, void* disp_layer_stack) {
    int seq = 0;
    bool should_log = next_sdm_trace(&seq);
    if (should_log) {
        emit_sdm_trace("%s_entry seq=%d self=%p display_ctx=%p stack=%p", name, seq, self,
                       display_ctx, disp_layer_stack);
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        if (should_log) {
            emit_sdm_trace("%s_missing seq=%d errno=%d", name, seq, errno);
        }
        return;
    }

    real_fn(self, display_ctx, disp_layer_stack);
    int saved_errno = errno;
    if (should_log) {
        emit_sdm_trace("%s_result seq=%d errno=%d self=%p display_ctx=%p stack=%p",
                       name, seq, saved_errno, self, display_ctx, disp_layer_stack);
    }
    errno = saved_errno;
}

int call_sdm_comp_context(const char* name, SdmCompContextFn real_fn, void* self,
                          void* display_ctx) {
    int seq = 0;
    bool should_log = next_sdm_trace(&seq);
    if (should_log) {
        emit_sdm_trace("%s_entry seq=%d self=%p display_ctx=%p", name, seq, self, display_ctx);
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        if (should_log) {
            emit_sdm_trace("%s_missing seq=%d errno=%d", name, seq, errno);
        }
        return 1;
    }

    int ret = real_fn(self, display_ctx);
    int saved_errno = errno;
    if (should_log || ret != 0) {
        emit_sdm_trace("%s_result seq=%d ret=%d errno=%d self=%p display_ctx=%p",
                       name, seq, ret, saved_errno, self, display_ctx);
    }
    errno = saved_errno;
    return ret;
}

void call_sdm_comp_needs_validate(const char* name, SdmCompNeedsValidateFn real_fn, void* self,
                                  void* display_ctx, bool* needs_validate) {
    int seq = 0;
    bool should_log = next_sdm_trace(&seq);
    int before = needs_validate != nullptr && *needs_validate ? 1 : 0;
    if (should_log) {
        emit_sdm_trace("%s_entry seq=%d self=%p display_ctx=%p needs_ptr=%p before=%d", name, seq,
                       self, display_ctx, needs_validate, before);
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        if (should_log) {
            emit_sdm_trace("%s_missing seq=%d errno=%d", name, seq, errno);
        }
        return;
    }

    real_fn(self, display_ctx, needs_validate);
    int saved_errno = errno;
    int after = needs_validate != nullptr && *needs_validate ? 1 : 0;
    if (should_log) {
        emit_sdm_trace("%s_result seq=%d errno=%d self=%p display_ctx=%p needs_ptr=%p after=%d",
                       name, seq, saved_errno, self, display_ctx, needs_validate, after);
    }
    errno = saved_errno;
}

int call_sdm_client_target_support(const char* name, SdmClientTargetSupportFn real_fn,
                                   void* self, uint32_t width, uint32_t height, int format,
                                   const void* color_metadata) {
    int seq = 0;
    bool should_log = next_sdm_trace(&seq);
    if (should_log) {
        emit_sdm_trace("%s_entry seq=%d self=%p %ux%u fmt=%d color=%p", name, seq, self, width,
                       height, format, color_metadata);
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        if (should_log) {
            emit_sdm_trace("%s_missing seq=%d errno=%d", name, seq, errno);
        }
        return 1;
    }

    int ret = real_fn(self, width, height, format, color_metadata);
    int saved_errno = errno;
    if (should_log || ret != 0) {
        emit_sdm_trace("%s_result seq=%d ret=%d errno=%d self=%p %ux%u fmt=%d color=%p", name,
                       seq, ret, saved_errno, self, width, height, format, color_metadata);
    }
    errno = saved_errno;
    return ret;
}

void atomic_req_lock() {
    while (__sync_lock_test_and_set(&g_atomic_req_lock, 1) != 0) {
    }
}

void atomic_req_unlock() {
    __sync_lock_release(&g_atomic_req_lock);
}

void prime_handle_lock() {
    while (__sync_lock_test_and_set(&g_prime_handle_lock, 1) != 0) {
    }
}

void prime_handle_unlock() {
    __sync_lock_release(&g_prime_handle_lock);
}

long long fd_stat_size(int fd) {
    struct stat st = {};
    if (fstat(fd, &st) == 0) {
        return static_cast<long long>(st.st_size);
    }
    return -1;
}

long long fd_seek_size(int fd) {
    off_t cur = lseek(fd, 0, SEEK_CUR);
    off_t end = lseek(fd, 0, SEEK_END);
    if (cur >= 0) {
        lseek(fd, cur, SEEK_SET);
    }
    return end >= 0 ? static_cast<long long>(end) : -1;
}

void track_prime_handle(int drm_fd, int prime_fd, uint32_t handle, long long stat_size,
                        long long seek_size) {
    prime_handle_lock();
    int empty = -1;
    for (int i = 0; i < kTrackedPrimeHandles; ++i) {
        if (g_prime_handles[i].drm_fd == drm_fd && g_prime_handles[i].handle == handle) {
            g_prime_handles[i].prime_fd = prime_fd;
            g_prime_handles[i].stat_size = stat_size;
            g_prime_handles[i].seek_size = seek_size;
            prime_handle_unlock();
            return;
        }
        if (empty < 0 && g_prime_handles[i].handle == 0) {
            empty = i;
        }
    }
    if (empty >= 0) {
        g_prime_handles[empty].drm_fd = drm_fd;
        g_prime_handles[empty].handle = handle;
        g_prime_handles[empty].prime_fd = prime_fd;
        g_prime_handles[empty].stat_size = stat_size;
        g_prime_handles[empty].seek_size = seek_size;
    }
    prime_handle_unlock();
}

PrimeHandleTrace find_prime_handle(int drm_fd, uint32_t handle) {
    PrimeHandleTrace result = {};
    result.drm_fd = drm_fd;
    result.handle = handle;
    result.prime_fd = -1;
    result.stat_size = -1;
    result.seek_size = -1;
    prime_handle_lock();
    for (int i = 0; i < kTrackedPrimeHandles; ++i) {
        if (g_prime_handles[i].drm_fd == drm_fd && g_prime_handles[i].handle == handle) {
            result = g_prime_handles[i];
            break;
        }
    }
    prime_handle_unlock();
    return result;
}

void track_atomic_alloc(const void* req) {
    if (req == nullptr) return;
    atomic_req_lock();
    for (int i = 0; i < kTrackedAtomicReqs; ++i) {
        if (g_atomic_reqs[i].req == req) {
            g_atomic_reqs[i].property_count = 0;
            atomic_req_unlock();
            return;
        }
    }
    for (int i = 0; i < kTrackedAtomicReqs; ++i) {
        if (g_atomic_reqs[i].req == nullptr) {
            g_atomic_reqs[i].req = req;
            g_atomic_reqs[i].property_count = 0;
            atomic_req_unlock();
            return;
        }
    }
    atomic_req_unlock();
}

int track_atomic_add_property(const void* req) {
    if (req == nullptr) return -1;
    int count = -1;
    atomic_req_lock();
    int empty = -1;
    for (int i = 0; i < kTrackedAtomicReqs; ++i) {
        if (g_atomic_reqs[i].req == req) {
            count = ++g_atomic_reqs[i].property_count;
            atomic_req_unlock();
            return count;
        }
        if (empty < 0 && g_atomic_reqs[i].req == nullptr) {
            empty = i;
        }
    }
    if (empty >= 0) {
        g_atomic_reqs[empty].req = req;
        g_atomic_reqs[empty].property_count = 1;
        count = 1;
    }
    atomic_req_unlock();
    return count;
}

int get_atomic_property_count(const void* req) {
    if (req == nullptr) return -1;
    int count = -1;
    atomic_req_lock();
    for (int i = 0; i < kTrackedAtomicReqs; ++i) {
        if (g_atomic_reqs[i].req == req) {
            count = g_atomic_reqs[i].property_count;
            break;
        }
    }
    atomic_req_unlock();
    return count;
}

int clear_atomic_req(const void* req) {
    if (req == nullptr) return -1;
    int count = -1;
    atomic_req_lock();
    for (int i = 0; i < kTrackedAtomicReqs; ++i) {
        if (g_atomic_reqs[i].req == req) {
            count = g_atomic_reqs[i].property_count;
            g_atomic_reqs[i].req = nullptr;
            g_atomic_reqs[i].property_count = 0;
            break;
        }
    }
    atomic_req_unlock();
    return count;
}

const char* flag_state(uint32_t flags, uint32_t flag) {
    return (flags & flag) != 0 ? "1" : "0";
}

unsigned long long addfb_required_bytes(uint32_t height, const uint32_t handles[4],
                                        const uint32_t pitches[4], const uint32_t offsets[4]) {
    unsigned long long required = 0;
    for (int i = 0; i < 4; ++i) {
        if (handles[i] == 0 || pitches[i] == 0) {
            continue;
        }
        unsigned long long end = static_cast<unsigned long long>(offsets[i]) +
                                 static_cast<unsigned long long>(pitches[i]) *
                                         static_cast<unsigned long long>(height);
        if (end > required) {
            required = end;
        }
    }
    return required;
}

void emit_addfb2_result(const char* name, int seq, int fd, uint32_t width, uint32_t height,
                        uint32_t pixel_format, const uint32_t handles[4],
                        const uint32_t pitches[4], const uint32_t offsets[4],
                        const uint64_t modifiers[4], uint32_t flags, uint32_t fb_id, int ret,
                        int saved_errno) {
    unsigned long long required = addfb_required_bytes(height, handles, pitches, offsets);
    PrimeHandleTrace h0 = find_prime_handle(fd, handles[0]);
    emit_drm_trace("%s seq=%d ret=%d errno=%d fd=%d %ux%u fmt=0x%x flags=0x%x fb=%u "
                   "required=%llu h0=%u prime0=%d stat0=%lld seek0=%lld",
                   name, seq, ret, saved_errno, fd, width, height, pixel_format, flags, fb_id,
                   required, handles[0], h0.prime_fd, h0.stat_size, h0.seek_size);
    emit_drm_trace("%s_arrays seq=%d handles=%u,%u,%u,%u pitches=%u,%u,%u,%u "
                   "offsets=%u,%u,%u,%u modifiers=0x%llx,0x%llx,0x%llx,0x%llx",
                   name, seq, handles[0], handles[1], handles[2], handles[3], pitches[0],
                   pitches[1], pitches[2], pitches[3], offsets[0], offsets[1], offsets[2],
                   offsets[3], static_cast<unsigned long long>(modifiers[0]),
                   static_cast<unsigned long long>(modifiers[1]),
                   static_cast<unsigned long long>(modifiers[2]),
                   static_cast<unsigned long long>(modifiers[3]));
}

void emit_status_line(const char* status) {
    char line[160];
    size_t pos = 0;
    append_str(line, sizeof(line), &pos, kPrefix);
    append_str(line, sizeof(line), &pos, " pid=");
    append_dec(line, sizeof(line), &pos, static_cast<long long>(getpid()));
    append_str(line, sizeof(line), &pos, " status=");
    append_str(line, sizeof(line), &pos, status);
    append_char(line, sizeof(line), &pos, '\n');
    write_line(line, pos);
}

void dump_maps(const char* phase) {
    if (g_trace_fd < 0 || g_maps_fd < 0) return;

    char line[128];
    size_t pos = 0;
    append_str(line, sizeof(line), &pos, kPrefix);
    append_str(line, sizeof(line), &pos, " maps-");
    append_str(line, sizeof(line), &pos, phase);
    append_str(line, sizeof(line), &pos, "-begin\n");
    write_line(line, pos);

    syscall(SYS_lseek, g_maps_fd, 0, SEEK_SET);
    char buf[2048];
    for (int i = 0; i < 32; ++i) {
        ssize_t n = static_cast<ssize_t>(syscall(SYS_read, g_maps_fd, buf, sizeof(buf)));
        if (n <= 0) break;
        syscall(SYS_write, g_trace_fd, buf, static_cast<size_t>(n));
    }

    pos = 0;
    append_str(line, sizeof(line), &pos, kPrefix);
    append_str(line, sizeof(line), &pos, " maps-");
    append_str(line, sizeof(line), &pos, phase);
    append_str(line, sizeof(line), &pos, "-end\n");
    write_line(line, pos);
}

struct sigaction* old_action_for_signal(int sig) {
    switch (sig) {
        case SIGSEGV:
            return &g_old_segv;
        case SIGBUS:
            return &g_old_bus;
        case SIGILL:
            return &g_old_ill;
        case SIGABRT:
            return &g_old_abrt;
        default:
            return nullptr;
    }
}

void reraise_signal(int sig) {
    struct sigaction action = {};
    action.sa_handler = SIG_DFL;
    sigemptyset(&action.sa_mask);
    sigaction(sig, &action, nullptr);
    syscall(SYS_tgkill, getpid(), syscall(SYS_gettid), sig);
}

void composer_signal_handler(int sig, siginfo_t* info, void* context) {
    if (g_handling_signal != 0) {
        reraise_signal(sig);
    }
    g_handling_signal = 1;

    char line[256];
    size_t pos = 0;
    append_str(line, sizeof(line), &pos, kPrefix);
    append_str(line, sizeof(line), &pos, " pid=");
    append_dec(line, sizeof(line), &pos, static_cast<long long>(getpid()));
    append_str(line, sizeof(line), &pos, " tid=");
    append_dec(line, sizeof(line), &pos, static_cast<long long>(syscall(SYS_gettid)));
    append_str(line, sizeof(line), &pos, " sig=");
    append_dec(line, sizeof(line), &pos, sig);
    append_str(line, sizeof(line), &pos, " code=");
    append_dec(line, sizeof(line), &pos, info != nullptr ? info->si_code : 0);
    append_str(line, sizeof(line), &pos, " fault=");
    append_hex(line, sizeof(line), &pos, reinterpret_cast<uintptr_t>(info != nullptr ? info->si_addr : nullptr));
    append_str(line, sizeof(line), &pos, " pc=");
    append_hex(line, sizeof(line), &pos, context_pc(context));
    append_str(line, sizeof(line), &pos, " lr=");
    append_hex(line, sizeof(line), &pos, context_lr(context));
    append_str(line, sizeof(line), &pos, " sp=");
    append_hex(line, sizeof(line), &pos, context_sp(context));
    append_char(line, sizeof(line), &pos, '\n');
    write_line(line, pos);
    dump_maps("signal");

    struct sigaction* old_action = old_action_for_signal(sig);
    if (old_action != nullptr) {
        if ((old_action->sa_flags & SA_SIGINFO) != 0 &&
            old_action->sa_sigaction != nullptr &&
            old_action->sa_sigaction != composer_signal_handler) {
            old_action->sa_sigaction(sig, info, context);
        } else if (old_action->sa_handler != nullptr && old_action->sa_handler != SIG_DFL &&
                   old_action->sa_handler != SIG_IGN) {
            old_action->sa_handler(sig);
        }
    }

    reraise_signal(sig);
}

void install_handler(int sig, struct sigaction* old_action) {
    struct sigaction action = {};
    action.sa_sigaction = composer_signal_handler;
    sigemptyset(&action.sa_mask);
    sigaddset(&action.sa_mask, SIGSEGV);
    sigaddset(&action.sa_mask, SIGBUS);
    sigaddset(&action.sa_mask, SIGILL);
    sigaddset(&action.sa_mask, SIGABRT);
    action.sa_flags = SA_SIGINFO | SA_RESTART;
    sigaction(sig, &action, old_action);
}

}  // namespace

extern "C" int _ZN3sdm11DisplayBase15CommitOrPrepareEPNS_10LayerStackE(void* self,
                                                                         void* layer_stack) {
    static SdmLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmLayerStackFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm11DisplayBase15CommitOrPrepareEPNS_10LayerStackE"));
    }
    return call_sdm_layer_stack("commit_or_prepare", real_fn, self, layer_stack);
}

extern "C" int _ZN3sdm11DisplayBase7PrepareEPNS_10LayerStackE(void* self, void* layer_stack) {
    static SdmLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmLayerStackFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm11DisplayBase7PrepareEPNS_10LayerStackE"));
    }
    return call_sdm_layer_stack("prepare", real_fn, self, layer_stack);
}

extern "C" int _ZN3sdm11DisplayBase6CommitEPNS_10LayerStackE(void* self, void* layer_stack) {
    static SdmLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmLayerStackFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm11DisplayBase6CommitEPNS_10LayerStackE"));
    }
    return call_sdm_layer_stack("commit", real_fn, self, layer_stack);
}

extern "C" int _ZN3sdm11DisplayBase11SetUpCommitEPNS_10LayerStackE(void* self,
                                                                    void* layer_stack) {
    static SdmLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmLayerStackFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm11DisplayBase11SetUpCommitEPNS_10LayerStackE"));
    }

    int seq = 0;
    bool should_log = next_sdm_trace(&seq);
    if (should_log) {
        emit_sdm_trace("setup_commit_entry seq=%d self=%p stack=%p", seq, self, layer_stack);
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        if (should_log) {
            emit_sdm_trace("setup_commit_missing seq=%d errno=%d", seq, errno);
        }
        return 1;
    }

    int ret = real_fn(self, layer_stack);
    int saved_errno = errno;
    if (should_log || ret != kSdmErrorNone) {
        emit_sdm_trace("setup_commit_result seq=%d ret=%d errno=%d self=%p stack=%p",
                       seq, ret, saved_errno, self, layer_stack);
    }
    errno = saved_errno;
    return ret;
}

extern "C" int _ZN3sdm11DisplayBase10PrePrepareEPNS_10LayerStackE(void* self,
                                                                   void* layer_stack) {
    static SdmLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmLayerStackFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm11DisplayBase10PrePrepareEPNS_10LayerStackE"));
    }
    return call_sdm_layer_stack("base_pre_prepare", real_fn, self, layer_stack);
}

extern "C" int _ZN3sdm11DisplayBase20BuildLayerStackStatsEPNS_10LayerStackE(
        void* self, void* layer_stack) {
    static SdmLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmLayerStackFn>(
                dlsym(RTLD_NEXT,
                      "_ZN3sdm11DisplayBase20BuildLayerStackStatsEPNS_10LayerStackE"));
    }
    return call_sdm_layer_stack("base_build_layer_stack_stats", real_fn, self, layer_stack);
}

extern "C" int _ZN3sdm14DisplayBuiltIn7PrepareEPNS_10LayerStackE(void* self,
                                                                  void* layer_stack) {
    static SdmLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmLayerStackFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm14DisplayBuiltIn7PrepareEPNS_10LayerStackE"));
    }
    return call_sdm_layer_stack("builtin_prepare", real_fn, self, layer_stack);
}

extern "C" int _ZN3sdm14DisplayBuiltIn10PrePrepareEPNS_10LayerStackE(void* self,
                                                                      void* layer_stack) {
    static SdmLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmLayerStackFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm14DisplayBuiltIn10PrePrepareEPNS_10LayerStackE"));
    }
    int seq = 0;
    bool should_log = next_sdm_trace(&seq);
    if (should_log) {
        emit_sdm_trace("builtin_pre_prepare_entry seq=%d self=%p stack=%p", seq, self,
                       layer_stack);
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        if (should_log) {
            emit_sdm_trace("builtin_pre_prepare_missing seq=%d errno=%d", seq, errno);
        }
        return 1;
    }

    int ret = real_fn(self, layer_stack);
    int saved_errno = errno;
    bool force_full_prepare = force_full_prepare_enabled();
    int force_seq = 0;
    bool force_allowed = false;
    if (force_full_prepare && ret == kSdmErrorNone) {
        force_seq = __sync_add_and_fetch(&g_force_full_prepare_seen, 1);
        force_allowed = force_seq <= kMaxForceFullPrepareCalls;
    }
    int out_ret = force_allowed ? kSdmErrorNotValidated : ret;
    if (should_log || out_ret != ret) {
        emit_sdm_trace("builtin_pre_prepare_result seq=%d ret=%d forced_ret=%d force=%d "
                       "force_seq=%d force_allowed=%d errno=%d self=%p stack=%p",
                       seq, ret, out_ret, force_full_prepare ? 1 : 0, force_seq,
                       force_allowed ? 1 : 0, saved_errno, self, layer_stack);
    }
    errno = saved_errno;
    return out_ret;
}

extern "C" int _ZN3sdm14DisplayBuiltIn20BuildLayerStackStatsEPNS_10LayerStackE(
        void* self, void* layer_stack) {
    static SdmLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmLayerStackFn>(
                dlsym(RTLD_NEXT,
                      "_ZN3sdm14DisplayBuiltIn20BuildLayerStackStatsEPNS_10LayerStackE"));
    }
    return call_sdm_layer_stack("builtin_build_layer_stack_stats", real_fn, self, layer_stack);
}

extern "C" int _ZN3sdm14DisplayBuiltIn11SetUpCommitEPNS_10LayerStackE(
        void* self, void* layer_stack) {
    static SdmLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmLayerStackFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm14DisplayBuiltIn11SetUpCommitEPNS_10LayerStackE"));
    }
    return call_sdm_layer_stack("builtin_setup_commit", real_fn, self, layer_stack);
}

extern "C" int _ZN3sdm14DisplayBuiltIn12CommitLockedEPNS_10LayerStackE(
        void* self, void* layer_stack) {
    static SdmLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmLayerStackFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm14DisplayBuiltIn12CommitLockedEPNS_10LayerStackE"));
    }
    return call_sdm_layer_stack("builtin_commit_locked", real_fn, self, layer_stack);
}

extern "C" bool _ZN3sdm11DisplayBase16IsValidateNeededEv(void* self) {
    static SdmBoolFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmBoolFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm11DisplayBase16IsValidateNeededEv"));
    }
    return call_sdm_bool("is_validate_needed", real_fn, self);
}

extern "C" bool _ZN3sdm14DisplayBuiltIn21CanSkipDisplayPrepareEPNS_10LayerStackE(
        void* self, void* layer_stack) {
    static SdmBoolLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmBoolLayerStackFn>(
                dlsym(RTLD_NEXT,
                      "_ZN3sdm14DisplayBuiltIn21CanSkipDisplayPrepareEPNS_10LayerStackE"));
    }
    return call_sdm_bool_layer_stack("can_skip_display_prepare", real_fn, self, layer_stack);
}

extern "C" int _ZN3sdm11DisplayBase22GetClientTargetSupportEjjNS_17LayerBufferFormatERK13ColorMetaData(
        void* self, uint32_t width, uint32_t height, int format, const void* color_metadata) {
    static SdmClientTargetSupportFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmClientTargetSupportFn>(
                dlsym(RTLD_NEXT,
                      "_ZN3sdm11DisplayBase22GetClientTargetSupportEjjNS_17LayerBufferFormatERK13ColorMetaData"));
    }
    return call_sdm_client_target_support("get_client_target_support", real_fn, self, width,
                                          height, format, color_metadata);
}

extern "C" int _ZN3sdm11DisplayBase23ValidateGPUTargetParamsEv(void* self) {
    static SdmNoArgIntFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmNoArgIntFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm11DisplayBase23ValidateGPUTargetParamsEv"));
    }
    int seq = 0;
    bool should_log = next_sdm_trace(&seq);
    if (should_log) {
        emit_sdm_trace("validate_gpu_target_params_entry seq=%d self=%p", seq, self);
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        if (should_log) {
            emit_sdm_trace("validate_gpu_target_params_missing seq=%d errno=%d", seq, errno);
        }
        return 1;
    }
    int ret = real_fn(self);
    int saved_errno = errno;
    if (should_log || ret != 0) {
        emit_sdm_trace("validate_gpu_target_params_result seq=%d ret=%d errno=%d self=%p", seq,
                       ret, saved_errno, self);
    }
    errno = saved_errno;
    return ret;
}

extern "C" int _ZN3sdm11CompManager10PrePrepareEPvPNS_14DispLayerStackE(
        void* self, void* display_ctx, void* disp_layer_stack) {
    static SdmCompLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmCompLayerStackFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm11CompManager10PrePrepareEPvPNS_14DispLayerStackE"));
    }
    return call_sdm_comp_layer_stack("comp_pre_prepare", real_fn, self, display_ctx,
                                     disp_layer_stack);
}

extern "C" void _ZN3sdm11CompManager13NeedsValidateEPvPb(void* self, void* display_ctx,
                                                          bool* needs_validate) {
    static SdmCompNeedsValidateFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmCompNeedsValidateFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm11CompManager13NeedsValidateEPvPb"));
    }
    call_sdm_comp_needs_validate("comp_needs_validate", real_fn, self, display_ctx,
                                 needs_validate);
}

extern "C" int _ZN3sdm11CompManager7PrepareEPvPNS_14DispLayerStackE(
        void* self, void* display_ctx, void* disp_layer_stack) {
    static SdmCompLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmCompLayerStackFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm11CompManager7PrepareEPvPNS_14DispLayerStackE"));
    }
    return call_sdm_comp_layer_stack("comp_prepare", real_fn, self, display_ctx,
                                     disp_layer_stack);
}

extern "C" int _ZN3sdm11CompManager11PostPrepareEPvPNS_14DispLayerStackE(
        void* self, void* display_ctx, void* disp_layer_stack) {
    static SdmCompLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmCompLayerStackFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm11CompManager11PostPrepareEPvPNS_14DispLayerStackE"));
    }
    return call_sdm_comp_layer_stack("comp_post_prepare", real_fn, self, display_ctx,
                                     disp_layer_stack);
}

extern "C" void _ZN3sdm11CompManager26PrepareStrategyConstraintsEPvPNS_14DispLayerStackE(
        void* self, void* display_ctx, void* disp_layer_stack) {
    static SdmCompVoidLayerStackFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmCompVoidLayerStackFn>(
                dlsym(RTLD_NEXT,
                      "_ZN3sdm11CompManager26PrepareStrategyConstraintsEPvPNS_14DispLayerStackE"));
    }
    call_sdm_comp_void_layer_stack("comp_prepare_strategy_constraints", real_fn, self,
                                   display_ctx, disp_layer_stack);
}

extern "C" int _ZN3sdm11CompManager13DoGpuFallbackEPv(void* self, void* display_ctx) {
    static SdmCompContextFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<SdmCompContextFn>(
                dlsym(RTLD_NEXT, "_ZN3sdm11CompManager13DoGpuFallbackEPv"));
    }
    return call_sdm_comp_context("comp_do_gpu_fallback", real_fn, self, display_ctx);
}

extern "C" drmModeAtomicReqPtr drmModeAtomicAlloc(void) {
    using RealFn = drmModeAtomicReqPtr (*)(void);
    static RealFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<RealFn>(dlsym(RTLD_NEXT, "drmModeAtomicAlloc"));
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        return nullptr;
    }

    drmModeAtomicReqPtr req = real_fn();
    track_atomic_alloc(req);
    if (drm_trace_enabled()) {
        emit_drm_trace("atomic_alloc req=%p", reinterpret_cast<void*>(req));
    }
    return req;
}

extern "C" int drmModeAtomicAddProperty(drmModeAtomicReqPtr req, uint32_t object_id,
                                         uint32_t property_id, uint64_t value) {
    using RealFn = int (*)(drmModeAtomicReqPtr, uint32_t, uint32_t, uint64_t);
    static RealFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<RealFn>(dlsym(RTLD_NEXT, "drmModeAtomicAddProperty"));
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        return -1;
    }

    int property_count = track_atomic_add_property(req);
    int ret = real_fn(req, object_id, property_id, value);
    int saved_errno = errno;
    int seq = __sync_add_and_fetch(&g_drm_add_property_seen, 1);
    if (drm_trace_enabled() && seq <= kMaxAtomicAddPropertyLogs) {
        emit_drm_trace("atomic_add seq=%d req=%p count=%d obj=%u prop=%u value=%llu ret=%d errno=%d",
                       seq, reinterpret_cast<void*>(req), property_count, object_id, property_id,
                       static_cast<unsigned long long>(value), ret, saved_errno);
    }
    errno = saved_errno;
    return ret;
}

extern "C" int drmModeAtomicCommit(int fd, const drmModeAtomicReqPtr req,
                                    uint32_t flags, void* user_data) {
    using RealFn = int (*)(int, const drmModeAtomicReqPtr, uint32_t, void*);
    static RealFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<RealFn>(dlsym(RTLD_NEXT, "drmModeAtomicCommit"));
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        return -1;
    }

    int seq = __sync_add_and_fetch(&g_drm_commit_seen, 1);
    bool should_log = drm_trace_enabled() && seq <= kMaxAtomicCommitLogs;
    int property_count = get_atomic_property_count(req);
    if (should_log) {
        emit_drm_trace("atomic_commit_entry seq=%d fd=%d req=%p props=%d flags=0x%x "
                       "allow_modeset=%s test_only=%s nonblock=%s page_flip_event=%s user=%p",
                       seq, fd, reinterpret_cast<void*>(const_cast<drmModeAtomicReqPtr>(req)),
                       property_count, flags, flag_state(flags, DRM_MODE_ATOMIC_ALLOW_MODESET),
                       flag_state(flags, DRM_MODE_ATOMIC_TEST_ONLY),
                       flag_state(flags, DRM_MODE_ATOMIC_NONBLOCK),
                       flag_state(flags, DRM_MODE_PAGE_FLIP_EVENT), user_data);
    }

    int ret = real_fn(fd, req, flags, user_data);
    int saved_errno = errno;
    if (should_log) {
        emit_drm_trace("atomic_commit_result seq=%d ret=%d errno=%d req=%p props=%d",
                       seq, ret, saved_errno,
                       reinterpret_cast<void*>(const_cast<drmModeAtomicReqPtr>(req)),
                       property_count);
    }
    errno = saved_errno;
    return ret;
}

extern "C" void drmModeAtomicFree(drmModeAtomicReqPtr req) {
    using RealFn = void (*)(drmModeAtomicReqPtr);
    static RealFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<RealFn>(dlsym(RTLD_NEXT, "drmModeAtomicFree"));
    }

    int property_count = clear_atomic_req(req);
    if (drm_trace_enabled()) {
        emit_drm_trace("atomic_free req=%p props=%d", reinterpret_cast<void*>(req), property_count);
    }
    if (real_fn != nullptr) {
        real_fn(req);
    }
}

extern "C" int drmPrimeFDToHandle(int fd, int prime_fd, uint32_t* handle) {
    using RealFn = int (*)(int, int, uint32_t*);
    static RealFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<RealFn>(dlsym(RTLD_NEXT, "drmPrimeFDToHandle"));
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        return -1;
    }

    long long stat_size = fd_stat_size(prime_fd);
    long long seek_size = fd_seek_size(prime_fd);
    int ret = real_fn(fd, prime_fd, handle);
    int saved_errno = errno;
    uint32_t out_handle = handle != nullptr ? *handle : 0;
    if (ret == 0 && out_handle != 0) {
        track_prime_handle(fd, prime_fd, out_handle, stat_size, seek_size);
    }
    if (drm_trace_enabled()) {
        emit_drm_trace("prime_fd_to_handle ret=%d errno=%d drm_fd=%d prime_fd=%d handle=%u "
                       "stat_size=%lld seek_size=%lld",
                       ret, saved_errno, fd, prime_fd, out_handle, stat_size, seek_size);
    }
    errno = saved_errno;
    return ret;
}

extern "C" int drmModeAddFB2(int fd, uint32_t width, uint32_t height, uint32_t pixel_format,
                              const uint32_t bo_handles[4], const uint32_t pitches[4],
                              const uint32_t offsets[4], uint32_t* buf_id, uint32_t flags) {
    using RealFn = int (*)(int, uint32_t, uint32_t, uint32_t, const uint32_t[4],
                           const uint32_t[4], const uint32_t[4], uint32_t*, uint32_t);
    static RealFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<RealFn>(dlsym(RTLD_NEXT, "drmModeAddFB2"));
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        return -1;
    }

    int seq = __sync_add_and_fetch(&g_drm_addfb2_seen, 1);
    int ret = real_fn(fd, width, height, pixel_format, bo_handles, pitches, offsets, buf_id, flags);
    int saved_errno = errno;
    bool should_log = drm_trace_enabled() && (seq <= kMaxAddFb2Logs || ret != 0);
    if (should_log) {
        uint64_t modifiers[4] = {};
        emit_addfb2_result("addfb2", seq, fd, width, height, pixel_format, bo_handles, pitches,
                           offsets, modifiers, flags, buf_id != nullptr ? *buf_id : 0, ret,
                           saved_errno);
    }
    errno = saved_errno;
    return ret;
}

extern "C" int drmModeAddFB2WithModifiers(int fd, uint32_t width, uint32_t height,
                                           uint32_t pixel_format,
                                           const uint32_t bo_handles[4],
                                           const uint32_t pitches[4],
                                           const uint32_t offsets[4],
                                           const uint64_t modifiers[4], uint32_t* buf_id,
                                           uint32_t flags) {
    using RealFn = int (*)(int, uint32_t, uint32_t, uint32_t, const uint32_t[4],
                           const uint32_t[4], const uint32_t[4], const uint64_t[4], uint32_t*,
                           uint32_t);
    static RealFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<RealFn>(dlsym(RTLD_NEXT, "drmModeAddFB2WithModifiers"));
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        return -1;
    }

    int seq = __sync_add_and_fetch(&g_drm_addfb2_seen, 1);
    int ret = real_fn(fd, width, height, pixel_format, bo_handles, pitches, offsets, modifiers,
                      buf_id, flags);
    int saved_errno = errno;
    bool should_log = drm_trace_enabled() && (seq <= kMaxAddFb2Logs || ret != 0);
    if (should_log) {
        uint64_t empty_modifiers[4] = {};
        emit_addfb2_result("addfb2_mod", seq, fd, width, height, pixel_format, bo_handles, pitches,
                           offsets, modifiers != nullptr ? modifiers : empty_modifiers, flags,
                           buf_id != nullptr ? *buf_id : 0, ret, saved_errno);
    }
    errno = saved_errno;
    return ret;
}

extern "C" int drmModeSetCrtc(int fd, uint32_t crtc_id, uint32_t buffer_id,
                               uint32_t x, uint32_t y, uint32_t* connectors, int count,
                               drmModeModeInfoPtr mode) {
    using RealFn = int (*)(int, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t*, int,
                           drmModeModeInfoPtr);
    static RealFn real_fn = nullptr;
    if (real_fn == nullptr) {
        real_fn = reinterpret_cast<RealFn>(dlsym(RTLD_NEXT, "drmModeSetCrtc"));
    }
    if (real_fn == nullptr) {
        errno = ENOSYS;
        return -1;
    }

    bool should_log = drm_trace_enabled();
    if (should_log) {
        emit_drm_trace("set_crtc_entry fd=%d crtc=%u fb=%u xy=%u,%u connector_count=%d mode=%p",
                       fd, crtc_id, buffer_id, x, y, count, reinterpret_cast<void*>(mode));
    }
    int ret = real_fn(fd, crtc_id, buffer_id, x, y, connectors, count, mode);
    int saved_errno = errno;
    if (should_log) {
        emit_drm_trace("set_crtc_result ret=%d errno=%d crtc=%u fb=%u", ret, saved_errno,
                       crtc_id, buffer_id);
    }
    errno = saved_errno;
    return ret;
}

__attribute__((constructor)) static void tb321fu_composer_crash_capture_ctor() {
    g_trace_fd = static_cast<int>(
            syscall(SYS_openat, AT_FDCWD, kTracePath, O_WRONLY | O_APPEND | O_CLOEXEC, 0));
    g_kmsg_fd = static_cast<int>(syscall(SYS_openat, AT_FDCWD, "/dev/kmsg", O_WRONLY | O_CLOEXEC, 0));
    g_maps_fd = static_cast<int>(
            syscall(SYS_openat, AT_FDCWD, "/proc/self/maps", O_RDONLY | O_CLOEXEC, 0));

    install_handler(SIGSEGV, &g_old_segv);
    install_handler(SIGBUS, &g_old_bus);
    install_handler(SIGILL, &g_old_ill);
    install_handler(SIGABRT, &g_old_abrt);

    emit_status_line(g_trace_fd >= 0 ? "ctor-ready" : "ctor-no-trace-fd");
    if (drm_trace_enabled()) {
        emit_drm_trace("ctor-ready atomic trace enabled");
        emit_sdm_trace("ctor-ready sdm trace enabled");
    }
    dump_maps("ctor");
}
