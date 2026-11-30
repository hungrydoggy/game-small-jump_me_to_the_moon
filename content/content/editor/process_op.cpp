#ifndef NDEBUG

#include "./process_op.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <vector>

#if defined(_WINDOWS)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include <wchar.h>
    #ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
        #define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
    #endif
#else
    #include <errno.h>
    #include <fcntl.h>
    #include <sys/wait.h>
    #include <unistd.h>
#endif



namespace fun_gate::ProcessOp {


void enableConsoleAnsiAndUtf8 () {
#if defined(_WINDOWS)
    SetConsoleOutputCP(CP_UTF8);
    for (DWORD std_id : {STD_OUTPUT_HANDLE, STD_ERROR_HANDLE}) {
        HANDLE h = GetStdHandle(std_id);
        if (h == INVALID_HANDLE_VALUE || h == nullptr) continue;
        DWORD mode = 0;
        if (GetConsoleMode(h, &mode)) {
            SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
#endif
}


#if defined(_WINDOWS)
static std::wstring utf8ToWide (const char* str) {
    if (!str || !str[0]) return {};
    int src_len = static_cast<int>(std::strlen(str));
    int dst_len = MultiByteToWideChar(CP_UTF8, 0, str, src_len, nullptr, 0);
    if (dst_len <= 0) return {};
    std::wstring out(static_cast<size_t>(dst_len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, str, src_len, out.data(), dst_len);
    return out;
}


static bool hasEnvKey (const std::wstring& entry, const wchar_t* key) {
    size_t key_len = std::wcslen(key);
    return entry.size() > key_len &&
           entry[key_len] == L'=' &&
           _wcsnicmp(entry.c_str(), key, key_len) == 0;
}


static std::vector<wchar_t> buildWindowsColorEnvBlock () {
    std::vector<std::wstring> entries;

    if (LPWCH raw = GetEnvironmentStringsW()) {
        for (const wchar_t* p = raw; *p != L'\0'; p += std::wcslen(p) + 1) {
            std::wstring entry(p);
            if (hasEnvKey(entry, L"XMAKE_COLORTERM") ||
                hasEnvKey(entry, L"CLICOLOR_FORCE") ||
                hasEnvKey(entry, L"FORCE_COLOR")) {
                continue;
            }
            entries.push_back(std::move(entry));
        }
        FreeEnvironmentStringsW(raw);
    }

    entries.emplace_back(L"XMAKE_COLORTERM=color256");
    entries.emplace_back(L"CLICOLOR_FORCE=1");
    entries.emplace_back(L"FORCE_COLOR=1");

    std::sort(entries.begin(), entries.end(), [](const std::wstring& a, const std::wstring& b) {
        return _wcsicmp(a.c_str(), b.c_str()) < 0;
    });

    std::vector<wchar_t> block;
    for (const auto& e : entries) {
        block.insert(block.end(), e.begin(), e.end());
        block.push_back(L'\0');
    }
    block.push_back(L'\0'); // double-null 종료
    return block;
}


static std::string __normalizeLineToUtf8 (const char* data, size_t len) {
    if (len == 0) return {};

    // 순수 ASCII(ANSI 색상 코드 포함)면 변환 없이 통과
    bool has_non_ascii = false;
    for (size_t i = 0; i < len; ++i) {
        if (static_cast<unsigned char>(data[i]) >= 0x80) {
            has_non_ascii = true;
            break;
        }
    }
    if (!has_non_ascii) {
        return std::string(data, len);
    }

    // 이미 유효한 UTF-8이면 그대로 유지
    int utf8_ok = MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, data, static_cast<int>(len), nullptr, 0
    );
    if (utf8_ok > 0) {
        return std::string(data, len);
    }

    // 유효한 UTF-8이 아니면 시스템 ANSI 코드페이지(CP949) -> UTF-16 -> UTF-8 변환
    int wlen = MultiByteToWideChar(CP_ACP, 0, data, static_cast<int>(len), nullptr, 0);
    if (wlen <= 0) {
        return std::string(data, len);
    }
    std::wstring wide(static_cast<size_t>(wlen), L'\0');
    MultiByteToWideChar(CP_ACP, 0, data, static_cast<int>(len), wide.data(), wlen);

    int u8len = WideCharToMultiByte(CP_UTF8, 0, wide.data(), wlen, nullptr, 0, nullptr, nullptr);
    if (u8len <= 0) {
        return std::string(data, len);
    }
    std::string out(static_cast<size_t>(u8len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), wlen, out.data(), u8len, nullptr, nullptr);
    return out;
}


static std::string __normalizeWindowsOutputToUtf8 (const std::string& raw) {
    std::string out;
    out.reserve(raw.size() + raw.size() / 4);

    size_t start = 0;
    while (start < raw.size()) {
        size_t nl  = raw.find('\n', start);
        size_t end = (nl == std::string::npos) ? raw.size() : (nl + 1);
        out += __normalizeLineToUtf8(raw.data() + start, end - start);
        start = end;
    }
    return out;
}
#endif


ProcessResult runProcessCaptureMerged (char const* cmd, char const* working_dir/*=*/) {
    ProcessResult res;
    if (!cmd || !cmd[0]) {
        return res;
    }

#if defined(_WINDOWS)
    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE hRead = nullptr;
    HANDLE hWrite = nullptr;
    if (!CreatePipe(&hRead, &hWrite, &sa, 0)) {
        return res;
    }

    SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);

    HANDLE hNullIn =
            CreateFileW(
                L"NUL",
                GENERIC_READ,
                FILE_SHARE_READ | FILE_SHARE_WRITE,
                &sa,
                OPEN_EXISTING,
                FILE_ATTRIBUTE_NORMAL,
                nullptr
            );

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput  = (hNullIn != INVALID_HANDLE_VALUE) ? hNullIn : nullptr;
    si.hStdOutput = hWrite;
    si.hStdError  = hWrite;

    std::wstring wcmd = utf8ToWide(cmd);
    std::wstring wdir = utf8ToWide(working_dir);
    std::vector<wchar_t> cmd_buf(wcmd.begin(), wcmd.end());
    cmd_buf.push_back(L'\0');

    std::vector<wchar_t> env_block = buildWindowsColorEnvBlock();
    const wchar_t* cwd = wdir.empty() ? nullptr : wdir.c_str();

    PROCESS_INFORMATION pi{};
    BOOL ok =
            CreateProcessW(
                nullptr,
                cmd_buf.data(),
                nullptr,
                nullptr,
                TRUE,
                CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT,
                env_block.data(),
                cwd,
                &si,
                &pi
            );

    CloseHandle(hWrite);
    if (hNullIn != INVALID_HANDLE_VALUE) {
        CloseHandle(hNullIn);
    }

    if (!ok) {
        CloseHandle(hRead);
        return res;
    }

    CloseHandle(pi.hThread);

    char buf[4096];
    DWORD bytes_read = 0;
    while (ReadFile(hRead, buf, sizeof(buf), &bytes_read, nullptr) && bytes_read > 0) {
        res.output.append(buf, bytes_read);
    }
    CloseHandle(hRead);

    res.output = __normalizeWindowsOutputToUtf8(res.output);

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 0;
    if (GetExitCodeProcess(pi.hProcess, &code)) {
        res.exit_code = static_cast<int>(code);
    }
    CloseHandle(pi.hProcess);

#else
    int pipefd[2];
    if (pipe(pipefd) != 0) {
        return res;
    }

    pid_t pid = fork();
    if (pid < 0) {
        close(pipefd[0]);
        close(pipefd[1]);
        return res;
    }

    if (pid == 0) {
        if (working_dir && working_dir[0]) {
            if (chdir(working_dir) != 0) {
                _exit(127);
            }
        }

        setenv("XMAKE_COLORTERM", "color256", 1);
        setenv("CLICOLOR_FORCE", "1", 1);
        setenv("FORCE_COLOR", "1", 1);

        int devnull = open("/dev/null", O_RDONLY);
        if (devnull >= 0) {
            dup2(devnull, STDIN_FILENO);
            close(devnull);
        }

        dup2(pipefd[1], STDOUT_FILENO);
        dup2(pipefd[1], STDERR_FILENO);
        close(pipefd[0]);
        close(pipefd[1]);

        execl("/bin/sh", "sh", "-c", cmd, static_cast<char*>(nullptr));
        _exit(127);
    }

    close(pipefd[1]);

    char buf[4096];
    for (;;) {
        ssize_t n = read(pipefd[0], buf, sizeof(buf));
        if (n > 0) {
            res.output.append(buf, static_cast<size_t>(n));
        } else if (n == -1 && errno == EINTR) {
            continue;
        } else {
            break;
        }
    }
    close(pipefd[0]);

    int status = 0;
    while (waitpid(pid, &status, 0) == -1) {
        if (errno != EINTR) {
            return res;
        }
    }

    if (WIFEXITED(status)) {
        res.exit_code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        res.exit_code = 128 + WTERMSIG(status);
    }
#endif  // #if defined(_WINDOWS)

    return res;
}


} // namespace fun_gate::ProcessOp
#endif  // #ifndef NDEBUG