#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <ucontext.h>
#include <unistd.h>

namespace {

static constexpr const char* kTracePath = "/metadata/tb321fu_composer_signal/composer_signal.txt";
static constexpr const char* kPrefix = "TB321FU_HWC_SIGNAL";

int g_trace_fd = -1;
int g_kmsg_fd = -1;
int g_maps_fd = -1;
volatile sig_atomic_t g_handling_signal = 0;
struct sigaction g_old_segv = {};
struct sigaction g_old_bus = {};
struct sigaction g_old_ill = {};
struct sigaction g_old_abrt = {};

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
    dump_maps("ctor");
}
