#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#include <string>

#include <sys/system_properties.h>

namespace {

constexpr off_t kQseeBase = 0xf4000;
constexpr off_t kAdbdBase = 0x104000;
constexpr off_t kBootBase = 0x114000;

std::string sanitize(std::string text, size_t limit = 210) {
    for (char& c : text) {
        if (c == '\0' || c == '\n' || c == '\r' || c == '\t') {
            c = ' ';
        }
    }
    if (text.size() > limit) {
        text.resize(limit);
    }
    return text;
}

std::string read_file(const std::string& path, size_t limit = 512) {
    int fd = TEMP_FAILURE_RETRY(open(path.c_str(), O_RDONLY | O_CLOEXEC));
    if (fd < 0) {
        return "ERR_OPEN_" + std::to_string(errno);
    }
    std::string out(limit, '\0');
    ssize_t bytes = TEMP_FAILURE_RETRY(read(fd, out.data(), out.size()));
    int saved_errno = errno;
    close(fd);
    if (bytes < 0) {
        return "ERR_READ_" + std::to_string(saved_errno);
    }
    out.resize(bytes);
    return sanitize(out);
}

std::string readlink_path(const std::string& path) {
    char buf[256];
    ssize_t bytes = readlink(path.c_str(), buf, sizeof(buf) - 1);
    if (bytes < 0) {
        return "ERR_READLINK_" + std::to_string(errno);
    }
    buf[bytes] = '\0';
    return sanitize(buf);
}

std::string prop(const char* name) {
    char value[PROP_VALUE_MAX] = {};
    int len = __system_property_get(name, value);
    if (len <= 0) {
        return "?";
    }
    return sanitize(value, 80);
}

long long monotonic_ms() {
    timespec ts {};
    clock_gettime(CLOCK_BOOTTIME, &ts);
    return static_cast<long long>(ts.tv_sec) * 1000LL + ts.tv_nsec / 1000000LL;
}

bool write_rawdump_at(off_t offset, const char* line) {
    static constexpr const char* kPaths[] = {
            "/dev/block/by-name/rawdump",
            "/dev/block/bootdevice/by-name/rawdump",
            "/dev/block/platform/soc/1d84000.ufshc/by-name/rawdump",
            "/dev/block/sda14",
    };
    for (const char* path : kPaths) {
        int fd = TEMP_FAILURE_RETRY(open(path, O_WRONLY | O_CLOEXEC));
        if (fd < 0) {
            continue;
        }
        char buf[256] = {};
        int len = snprintf(buf, sizeof(buf), "%s", line);
        if (len < 0) {
            close(fd);
            return false;
        }
        if (len >= static_cast<int>(sizeof(buf))) {
            len = sizeof(buf) - 1;
        }
        ssize_t rc = TEMP_FAILURE_RETRY(pwrite(fd, buf, static_cast<size_t>(len), offset));
        int saved_errno = errno;
        close(fd);
        if (rc >= 0) {
            return true;
        }
        errno = saved_errno;
    }
    return false;
}

void write_kmsg(const char* line) {
    int fd = TEMP_FAILURE_RETRY(open("/dev/kmsg", O_WRONLY | O_CLOEXEC));
    if (fd < 0) {
        return;
    }
    dprintf(fd, "<0>TB321FU_BOOTMARK:%s\n", line);
    close(fd);
}

void emit(off_t base, int sample, int line_no, const char* fmt, ...) {
    char body[192];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(body, sizeof(body), fmt, ap);
    va_end(ap);

    char line[256];
    snprintf(line, sizeof(line), "H52:s=%d:l=%d:t=%lld:%s", sample, line_no, monotonic_ms(),
             body);
    write_rawdump_at(base + static_cast<off_t>(sample) * 0x1000 + line_no * 0x100, line);
    write_kmsg(line);
}

std::string proc_start_time(pid_t pid) {
    std::string stat = read_file("/proc/" + std::to_string(pid) + "/stat", 2048);
    if (stat.rfind("ERR_", 0) == 0) {
        return stat;
    }
    size_t end = stat.rfind(')');
    if (end == std::string::npos || end + 2 >= stat.size()) {
        return "ERR_STAT_FORMAT";
    }
    const char* p = stat.c_str() + end + 2;
    int field = 3;
    while (*p != '\0' && field < 22) {
        while (*p == ' ') ++p;
        const char* start = p;
        while (*p != '\0' && *p != ' ') ++p;
        if (field == 22) {
            return std::string(start, p - start);
        }
        ++field;
    }
    return "ERR_STAT_SHORT";
}

pid_t pid_by_cmdline(const char* needle) {
    DIR* dir = opendir("/proc");
    if (dir == nullptr) {
        return -errno;
    }
    pid_t found = 0;
    dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (entry->d_name[0] < '0' || entry->d_name[0] > '9') {
            continue;
        }
        pid_t pid = static_cast<pid_t>(atoi(entry->d_name));
        std::string cmd = read_file("/proc/" + std::to_string(pid) + "/cmdline", 512);
        if (cmd.find(needle) != std::string::npos) {
            found = pid;
            break;
        }
    }
    closedir(dir);
    return found;
}

void emit_proc(off_t base, int sample, int first_line, const char* label, pid_t pid) {
    if (pid <= 0) {
        emit(base, sample, first_line, "%s_pid=%d", label, pid);
        return;
    }
    const std::string dir = "/proc/" + std::to_string(pid);
    emit(base, sample, first_line, "%s_pid=%d start=%s exe=%s", label, pid,
         proc_start_time(pid).c_str(), readlink_path(dir + "/exe").c_str());
    emit(base, sample, first_line + 1, "%s_cmd=%s", label, read_file(dir + "/cmdline").c_str());
    emit(base, sample, first_line + 2, "%s_comm=%s wchan=%s", label,
         read_file(dir + "/comm").c_str(), read_file(dir + "/wchan").c_str());
    emit(base, sample, first_line + 3, "%s_status=%s", label, read_file(dir + "/status", 1024).c_str());
}

void sample_once(int sample) {
    pid_t qsee = pid_by_cmdline("qseecomd");
    pid_t adbd = pid_by_cmdline("adbd");
    pid_t zygote = pid_by_cmdline("zygote");
    pid_t system_server = pid_by_cmdline("system_server");

    emit_proc(kQseeBase, sample, 0, "qsee", qsee);
    emit(kQseeBase, sample, 4, "qsee_prop=%s qseehal=%s keymint=%s ks2=%s",
         prop("init.svc.vendor.qseecomd").c_str(), prop("init.svc.qseecom-service").c_str(),
         prop("init.svc.vendor.keymint-qti").c_str(), prop("init.svc.keystore2").c_str());

    emit_proc(kAdbdBase, sample, 0, "adbd", adbd);
    emit(kAdbdBase, sample, 4, "adbd_prop=%s usb_state=%s usb_config=%s usb_controller=%s",
         prop("init.svc.adbd").c_str(), prop("sys.usb.state").c_str(),
         prop("sys.usb.config").c_str(), prop("ro.boot.usbcontroller").c_str());

    emit(kBootBase, sample, 0, "boot_completed=%s dev_boot=%s bootanim=%s",
         prop("sys.boot_completed").c_str(), prop("dev.bootcomplete").c_str(),
         prop("service.bootanim.exit").c_str());
    emit(kBootBase, sample, 1, "zygote_prop=%s system_server_prop=%s surfaceflinger=%s",
         prop("init.svc.zygote").c_str(), prop("init.svc.system_server").c_str(),
         prop("init.svc.surfaceflinger").c_str());
    emit(kBootBase, sample, 2, "pids qsee=%d adbd=%d zygote=%d system_server=%d", qsee, adbd,
         zygote, system_server);
    emit_proc(kBootBase, sample, 3, "zygote", zygote);
    emit_proc(kBootBase, sample, 7, "system_server", system_server);
}

}  // namespace

int main() {
    constexpr int kDelaysMs[] = {0, 1000, 3000, 6000, 12000, 30000, 60000};
    int elapsed_ms = 0;
    for (int i = 0; i < static_cast<int>(sizeof(kDelaysMs) / sizeof(kDelaysMs[0])); ++i) {
        int sleep_ms = kDelaysMs[i] - elapsed_ms;
        if (sleep_ms > 0) {
            usleep(static_cast<useconds_t>(sleep_ms) * 1000);
            elapsed_ms = kDelaysMs[i];
        }
        sample_once(i);
    }
    return 0;
}
