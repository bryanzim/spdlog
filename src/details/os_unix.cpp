// Copyright(c) 2015-present, Gabi Melman & spdlog contributors.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#include "spdlog/details/os.h"

#include "spdlog/common.h"

#ifdef _WIN32
#elif defined(__linux__)
    #include <fcntl.h>
    #include <sys/stat.h>
    #include <sys/syscall.h>  // Use gettid() syscall under linux to get thread id
    #include <unistd.h>
#elif defined(_AIX)
    #include <fcntl.h>
    #include <pthread.h>  // for pthread_getthrds_np
    #include <sys/stat.h>
    #include <unistd.h>
#elif defined(__DragonFly__) || defined(__FreeBSD__)
    #include <fcntl.h>
    #include <pthread_np.h>  // for pthread_getthreadid_np
    #include <sys/stat.h>
    #include <unistd.h>
#elif defined(__NetBSD__)
    #include <fcntl.h>
    #include <lwp.h>  // for _lwp_self
    #include <sys/stat.h>
    #include <unistd.h>
#elif defined(__sun)
    #include <fcntl.h>
    #include <sys/stat.h>
    #include <thread.h>  // for thr_self
    #include <unistd.h>
#elif defined(__APPLE__)
    #include <AvailabilityMacros.h>
    #include <fcntl.h>
    #include <sys/stat.h>
    #include <unistd.h>
#else
    #include <fcntl.h>
    #include <sys/stat.h>
    #include <unistd.h>
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <thread>

#ifndef __has_feature           // Clang - feature checking macros.
    #define __has_feature(x) 0  // Compatibility with non-clang compilers.
#endif

SPDLOG_NAMESPACE_BEGIN
namespace details
{
namespace os
{

[[nodiscard]] log_clock::time_point now() noexcept
{
#if defined __linux__ && defined SPDLOG_CLOCK_COARSE
    timespec ts{};
    ::clock_gettime(CLOCK_REALTIME_COARSE, &ts);
    return std::chrono::time_point<log_clock, typename log_clock::duration>(
        std::chrono::duration_cast<typename log_clock::duration>(std::chrono::seconds(ts.tv_sec) +
                                                                 std::chrono::nanoseconds(ts.tv_nsec)));

#else
    return log_clock::now();
#endif
}
[[nodiscard]] std::tm localtime(const std::time_t& time_tt) noexcept
{
    std::tm tm{};
    const auto* rv{ ::localtime_r(&time_tt, &tm) };
    return rv != nullptr ? tm : std::tm{};
}

[[nodiscard]] std::tm localtime() noexcept
{
    std::time_t now_t{ std::time(nullptr) };
    return localtime(now_t);
}

[[nodiscard]] std::tm gmtime(const std::time_t& time_tt) noexcept
{
    std::tm tm{};
    ::gmtime_r(&time_tt, &tm);
    return tm;
}

[[nodiscard]] std::tm gmtime() noexcept
{
    std::time_t now_t{ std::time(nullptr) };
    return gmtime(now_t);
}

// fopen_s on non windows for writing
[[nodiscard]] bool fopen_s(std::FILE** const fp, const filename_t& filename, const filename_t& mode)
{
#if defined(SPDLOG_PREVENT_CHILD_FD)
    const int mode_flag = mode == SPDLOG_FILENAME_T("ab") ? O_APPEND : O_TRUNC;
    const int fd{ ::open((filename.c_str()), O_CREAT | O_WRONLY | O_CLOEXEC | mode_flag, mode_t(0644)) };
    if (fd == -1)
    {
        return true;
    }
    *fp = ::fdopen(fd, mode.c_str());
    if (*fp == nullptr)
    {
        ::close(fd);
    }
#else
    *fp = std::fopen((filename.c_str()), mode.c_str());
#endif
    return *fp == nullptr;
}

// Return file size according to open FILE* object
[[nodiscard]] std::size_t filesize(std::FILE* const f)
{
    if (f == nullptr)
    {
        throw_spdlog_ex("Failed getting file size. fd is null");
    }

    // OpenBSD and AIX doesn't compile with :: before the fileno(..)
#if defined(__OpenBSD__) || defined(_AIX)
    const int fd{ fileno(f) };
#else
    const int fd{ ::fileno(f) };
#endif
    // 64 bits(but not in osx, linux/musl or cygwin, where fstat64 is deprecated)
#if ((defined(__linux__) && defined(__GLIBC__)) || defined(__sun) || defined(_AIX)) && (defined(__LP64__) || defined(_LP64))
    struct stat64 st{};
    if (::fstat64(fd, &st) == 0)
    {
        return static_cast<std::size_t>(st.st_size);
    }
#else  // other unix or linux 32 bits or cygwin
    struct stat st{};
    if (::fstat(fd, &st) == 0)
    {
        return static_cast<std::size_t>(st.st_size);
    }
#endif
    throw_spdlog_ex("Failed getting file size from fd", errno);
    return 0U;  // will not be reached.
}

// Return utc offset in minutes (0 on failure to compute offset)
[[nodiscard]] int utc_minutes_offset([[maybe_unused]] const std::tm& tm)
{
#if defined(SPDLOG_NO_TZ_OFFSET)
    return 0;
#else
    #if defined(sun) || defined(__sun) || defined(_AIX) || (defined(__NEWLIB__) && !defined(__TM_GMTOFF)) || \
        (!defined(__APPLE__) && !defined(_BSD_SOURCE) && !defined(_GNU_SOURCE) &&                            \
         (!defined(_POSIX_VERSION) || (_POSIX_VERSION < 202405L)))
    // 'tm_gmtoff' field is BSD extension and it's missing on SunOS/Solaris
    struct helper
    {
        static long int calculate_gmt_offset(const std::tm& localtm = details::os::localtime(),
                                             const std::tm& gmtm = details::os::gmtime())
        {
            const int local_year{ localtm.tm_year + (1900 - 1) };
            const int gmt_year{ gmtm.tm_year + (1900 - 1) };

            const long int days{ // difference in day of year
                                 localtm.tm_yday -
                                 gmtm.tm_yday

                                 // + intervening leap days
                                 + ((local_year >> 2) - (gmt_year >> 2)) - (local_year / 100 - gmt_year / 100) +
                                 ((local_year / 100 >> 2) - (gmt_year / 100 >> 2))

                                 // + difference in years * 365 */
                                 + static_cast<long int>(local_year - gmt_year) * 365
            };

            const long int hours{ (24 * days) + (localtm.tm_hour - gmtm.tm_hour) };
            const long int mins{ (60 * hours) + (localtm.tm_min - gmtm.tm_min) };
            const long int secs{ (60 * mins) + (localtm.tm_sec - gmtm.tm_sec) };

            return secs;
        }
    };

    const auto offset_seconds{ helper::calculate_gmt_offset(tm) };
    #else
    const auto offset_seconds{ tm.tm_gmtoff };
    #endif
    return static_cast<int>(offset_seconds / 60);
#endif  // SPDLOG_NO_TZ_OFFSET
}

// Return current thread id as std::size_t
// It exists because the std::this_thread::get_id() is much slower(especially
// under VS 2013)
[[nodiscard]] std::size_t _thread_id() noexcept
{
#if defined(__linux__)
    #if defined(__ANDROID__) && defined(__ANDROID_API__) && (__ANDROID_API__ < 21)
        #define SYS_gettid __NR_gettid
    #endif
    return static_cast<std::size_t>(::syscall(SYS_gettid));
#elif defined(_AIX)
    struct __pthrdsinfo buf;
    int reg_size{ 0 };
    pthread_t pt{ ::pthread_self() };
    const int retval{ ::pthread_getthrds_np(&pt, PTHRDSINFO_QUERY_TID, &buf, sizeof(buf), nullptr, &reg_size) };
    const int tid{ (!retval) ? buf.__pi_tid : 0 };
    return static_cast<std::size_t>(tid);
#elif defined(__DragonFly__) || defined(__FreeBSD__)
    return static_cast<std::size_t>(::pthread_getthreadid_np());
#elif defined(__NetBSD__)
    return static_cast<std::size_t>(::_lwp_self());
#elif defined(__OpenBSD__)
    return static_cast<std::size_t>(::getthrid());
#elif defined(__sun)
    return static_cast<std::size_t>(::thr_self());
#elif __APPLE__
    std::uint64_t tid{};
    // There is no pthread_threadid_np prior to Mac OS X 10.6, and it is not supported on any PPC,
    // including 10.6.8 Rosetta. __POWERPC__ is Apple-specific define encompassing ppc and ppc64.
    #ifdef MAC_OS_X_VERSION_MAX_ALLOWED
    {
        #if (MAC_OS_X_VERSION_MAX_ALLOWED < 1060) || defined(__POWERPC__)
        tid = ::pthread_mach_thread_np(::pthread_self());
        #elif MAC_OS_X_VERSION_MIN_REQUIRED < 1060
        if (&::pthread_threadid_np)
        {
            ::pthread_threadid_np(nullptr, &tid);
        }
        else
        {
            tid = ::pthread_mach_thread_np(::pthread_self());
        }
        #else
        ::pthread_threadid_np(nullptr, &tid);
        #endif
    }
    #else
    ::pthread_threadid_np(nullptr, &tid);
    #endif
    return static_cast<std::size_t>(tid);
#else  // Default to standard C++11 (other Unix)
    return static_cast<std::size_t>(std::hash<std::thread::id>()(std::this_thread::get_id()));
#endif
}

// Return current thread id as std::size_t (from thread local storage)
[[nodiscard]] std::size_t thread_id() noexcept
{
#if defined(SPDLOG_NO_TLS)
    return _thread_id();
#else  // cache thread id in tls
    static thread_local const std::size_t tid{ _thread_id() };
    return tid;
#endif
}

void sleep_for_millis(const unsigned int milliseconds) noexcept
{
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

[[nodiscard]] std::string filename_to_str(const filename_t& filename)
{
    static_assert(std::is_same_v<filename_t::value_type, char>, "filename_t type must be char");
    return filename;
}

[[nodiscard]] int pid() noexcept
{
    return static_cast<int>(::getpid());
}

// Determine if the terminal supports colors
// Based on: https://github.com/agauniyal/rang/
[[nodiscard]] bool is_color_terminal() noexcept
{
    static const bool result = []()
    {
        const char* env_colorterm_p{ std::getenv("COLORTERM") };
        if (env_colorterm_p != nullptr)
        {
            return true;
        }

        static constexpr std::array<const char*, 16> terms = { { "ansi", "color", "console", "cygwin", "gnome", "konsole",
                                                                 "kterm", "linux", "msys", "putty", "rxvt", "screen", "vt100",
                                                                 "xterm", "alacritty", "vt102" } };

        const char* env_term_p{ std::getenv("TERM") };
        if (env_term_p == nullptr)
        {
            return false;
        }

        return std::any_of(terms.begin(), terms.end(),
                           [&](const char* term)
                           {
                               return std::strstr(env_term_p, term) != nullptr;
                           });
    }();

    return result;
}

// Determine if the terminal attached
// Source: https://github.com/agauniyal/rang/
[[nodiscard]] bool in_terminal(std::FILE* const file) noexcept
{
    return ::isatty(::fileno(file)) != 0;
}

[[nodiscard]] std::string getenv(const char* const field)
{
    char* buf{ std::getenv(field) };
    return buf != nullptr ? std::string(buf) : std::string{};
}

// Do fsync by FILE pointer
// Return true on success
[[nodiscard]] bool fsync(std::FILE* const fp)
{
    return ::fsync(::fileno(fp)) == 0;
}

// Non locking ::fwrite if possible (SPDLOG_FWRITE_UNLOCKED defined) or use the regular locking fwrite
[[nodiscard]] bool fwrite_bytes(const void* const ptr, const std::size_t n_bytes, std::FILE* const fp)
{
#if defined(SPDLOG_FWRITE_UNLOCKED)
    return ::fwrite_unlocked(ptr, 1, n_bytes, fp) == n_bytes;
#else
    return std::fwrite(ptr, 1, n_bytes, fp) == n_bytes;
#endif
}

}  // namespace os
}  // namespace details
SPDLOG_NAMESPACE_END
