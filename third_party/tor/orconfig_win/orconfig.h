/* orconfig.h for Windows x86_64 — adapted from Linux configure output */
#ifndef ORCONFIG_H_WIN_
#define ORCONFIG_H_WIN_

/* Approximate date when this software was released. */
#define APPROX_RELEASE_DATE "2024-10-24"

/* tor's build directory */
#define BUILDDIR ""

/* Compiler name */
#define COMPILER "MSVC"

/* Compiler vendor */
#define COMPILER_VENDOR "microsoft"

/* Compiler version */
#define COMPILER_VERSION ""

/* tor's configuration directory */
#define CONFDIR ""

/* Flags passed to configure */
#define CONFIG_FLAGS ""

/* Define to 1 iff memset(0) sets doubles to 0.0 */
#define DOUBLE_0_REP_IS_ZERO_BYTES 1

/* Defined if we're building with OpenSSL or LibreSSL */
#define ENABLE_OPENSSL 1

/* We statically link with EquiX */
#define EQUIX_STATIC 1

#define FLEXIBLE_ARRAY_MEMBER /**/

/* Output size in bytes for the internal customization of HashX */
#define HASHX_SIZE 8

/* We statically link with HashX */
#define HASHX_STATIC 1

/* Windows does NOT have these Unix headers/functions */
/* #undef HAVE_ACCEPT4 */
/* #undef HAVE_ARPA_INET_H */
/* #undef HAVE_BACKTRACE */
/* #undef HAVE_BACKTRACE_SYMBOLS_FD */
/* #undef HAVE_CAP_SET_PROC */
/* #undef HAVE_EXECINFO_H */
/* #undef HAVE_EVENTFD */
/* #undef HAVE_EXPLICIT_BZERO */
/* #undef HAVE_EXTERN_ENVIRON_DECLARED */
/* #undef HAVE_FLOCK */
/* #undef HAVE_FSYNC */
/* #undef HAVE_GETDELIM */
/* #undef HAVE_GETENTROPY */
/* #undef HAVE_GETHOSTBYNAME_R */
/* #undef HAVE_GETHOSTBYNAME_R_6_ARG */
/* #undef HAVE_GETIFADDRS */
/* #undef HAVE_GETLINE */
/* #undef HAVE_GETRESGID */
/* #undef HAVE_GETRESUID */
/* #undef HAVE_GETRLIMIT */
/* #undef HAVE_GET_CURRENT_DIR_NAME */
/* #undef HAVE_GLOB */
/* #undef HAVE_GLOB_H */
/* #undef HAVE_GMTIME_R */
/* #undef HAVE_GNU_GET_LIBC_VERSION */
/* #undef HAVE_GNU_LIBC_VERSION_H */
/* #undef HAVE_GRP_H */
/* #undef HAVE_IFADDRS_H */
/* #undef HAVE_INET_ATON */
/* #undef HAVE_IOCTL */
/* #undef HAVE_KIST_SUPPORT */
/* #undef HAVE_LIBCAP */
/* #undef HAVE_LINUX_IF_H */
/* #undef HAVE_LINUX_NETFILTER_IPV4_H */
/* #undef HAVE_LINUX_NETFILTER_IPV6_IP6_TABLES_H */
/* #undef HAVE_LINUX_TYPES_H */
/* #undef HAVE_LOCALTIME_R */
/* #undef HAVE_LZMA */
/* #undef HAVE_MADVISE */
/* #undef HAVE_MEMMEM */
/* #undef HAVE_MLOCKALL */
/* #undef HAVE_MMAP */
/* #undef HAVE_NETDB_H */
/* #undef HAVE_NETINET_IN_H */
/* #undef HAVE_NETINET_IN6_H */
/* #undef HAVE_NET_IF_H */
/* #undef HAVE_PIPE */
/* #undef HAVE_PIPE2 */
/* #undef HAVE_PRCTL */
/* #undef HAVE_PTHREAD_CONDATTR_SETCLOCK */
/* #undef HAVE_PTHREAD_CREATE */
/* #undef HAVE_PTHREAD_H */
/* #undef HAVE_PWD_H */
/* #undef HAVE_RLIM_T */
/* #undef HAVE_SA_FAMILY_T */
/* #undef HAVE_SIGACTION */
/* #undef HAVE_SOCKETPAIR */
/* #undef HAVE_STATVFS */
/* #undef HAVE_STRCASECMP */
/* #undef HAVE_STRINGS_H */
/* #undef HAVE_STRLCAT */
/* #undef HAVE_STRLCPY */
/* #undef HAVE_STRPTIME */
/* #undef HAVE_STRTOK_R */
/* #undef HAVE_SYSCONF */
/* #undef HAVE_SYSLOG_H */
/* #undef HAVE_SYSTEMD */
/* #undef HAVE_SYSTEMD_209 */
/* #undef HAVE_SYS_CAPABILITY_H */
/* #undef HAVE_SYS_EVENTFD_H */
/* #undef HAVE_SYS_FCNTL_H */
/* #undef HAVE_SYS_FILE_H */
/* #undef HAVE_SYS_IOCTL_H */
/* #undef HAVE_SYS_MMAN_H */
/* #undef HAVE_SYS_PRCTL_H */
/* #undef HAVE_SYS_RANDOM_H */
/* #undef HAVE_SYS_RESOURCE_H */
/* #undef HAVE_SYS_SELECT_H */
/* #undef HAVE_SYS_SOCKET_H */
/* #undef HAVE_SYS_STATVFS_H */
/* #undef HAVE_SYS_SYSCALL_H */
/* #undef HAVE_SYS_UCONTEXT_H */
/* #undef HAVE_SYS_UN_H */
/* #undef HAVE_SYS_WAIT_H */
/* #undef HAVE_TIMEGM */
/* #undef HAVE_TRUNCATE */
/* #undef HAVE_UCONTEXT_H */
/* #undef HAVE_UNAME */
/* #undef HAVE_UNISTD_H */
/* #undef HAVE_USLEEP */
/* #undef HAVE_UTIME_H */
/* #undef HAVE_U_CHAR */
/* #undef HAVE_VASPRINTF */
/* #undef HAVE_ZSTD */
/* #undef USE_TRANSPARENT */

/* Windows DOES have these */
#define HAVE_ATTR_FALLTHROUGH 1
/* ed25519-donna uses FALLTHROUGH but doesn't include compat_compiler.h */
#ifndef FALLTHROUGH
#define FALLTHROUGH __attribute__((fallthrough))
#endif
#define HAVE_CFLAG_WNULL_DEREFERENCE 1
#define HAVE_CFLAG_WOVERLENGTH_STRINGS 1
#define HAVE_CLOCK_GETTIME 1
#define HAVE_ERRNO_H 1
#define HAVE_ERR_LOAD_KDF_STRINGS 1
#define HAVE_EVDNS_BASE_GET_NAMESERVER_ADDR 1
#define HAVE_EVENT2_BUFFEREVENT_SSL_H 1
#define HAVE_EVENT2_DNS_H 1
#define HAVE_EVENT2_EVENT_H 1
#define HAVE_EVP_PBE_SCRYPT 1
#define HAVE_EVUTIL_SECURE_RNG_ADD_BYTES 1
#define HAVE_EVUTIL_SECURE_RNG_SET_URANDOM_DEVICE_FILE 1
#define HAVE_FCNTL_H 1
#define HAVE_FTIME 1
#define HAVE_GETADDRINFO 1
#define HAVE_GETTIMEOFDAY 1
#define HAVE_INTTYPES_H 1
#define HAVE_LIMITS_H 1
#define HAVE_MACRO__FUNCTION__ 1
#define HAVE_MACRO__func__ 1
#define HAVE_MALLOC_H 1
#define HAVE_SIGNAL_H 1
#define HAVE_SNPRINTF 1
#define HAVE_SSIZE_T 1
#define HAVE_SSL_CIPHER_FIND 1
#define HAVE_SSL_CTX_SET_SECURITY_LEVEL 1
#define HAVE_SSL_GET_CLIENT_CIPHERS 1
#define HAVE_SSL_GET_CLIENT_RANDOM 1
#define HAVE_SSL_GET_SERVER_RANDOM 1
#define HAVE_SSL_SESSION_GET_MASTER_KEY 1
#define HAVE_STDATOMIC_H 1
#define HAVE_STDINT_H 1
#define HAVE_STDIO_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_STRNCASECMP 1
#define HAVE_STRNLEN 1
#define HAVE_STRTOULL 1
#define HAVE_STRUCT_IN6_ADDR 1
#define HAVE_STRUCT_SOCKADDR_IN6 1
#define HAVE_STRUCT_TIMEVAL_TV_SEC 1
/* #undef HAVE_SYS_PARAM_H */
#define HAVE_SYS_STAT_H 1
/* #undef HAVE_SYS_TIME_H */
#define HAVE_SYS_TYPES_H 1
#define HAVE_TIME_H 1
#define HAVE_TLS_METHOD 1
#define HAVE_VSNPRINTF 1
#define HAVE_WCHAR_H 1

/* Windows-specific functions */
#define HAVE_DECL_SECUREZEROMEMORY 1
#define HAVE_SECUREZEROMEMORY 1
#define HAVE_DECL__GETWCH 1
#define HAVE__VSCPRINTF 1
#define HAVE_SYS_UTIME_H 1

/* pid_t is not defined on Windows */
#ifndef _PID_T_DEFINED
#define _PID_T_DEFINED
typedef int pid_t;
#endif

/* POSIX functions that Windows names differently */
#include <process.h>
#include <io.h>
#include <direct.h>
#include <sys/utime.h>
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#define getpid _getpid
#define open _open
#define close _close
#define read _read
#define write _write
#define lseek _lseek
#define unlink _unlink
/* mkdir — Tor's Windows code already calls mkdir(dir) with one arg */
#define rmdir _rmdir
#define utime _utime
#define access _access
#define fileno _fileno
#define ftruncate _chsize
#define strdup _strdup
#define fdopen _fdopen
#define isatty _isatty
#define getcwd _getcwd
#define chdir _chdir
#define umask _umask
#define putenv _putenv
#define S_ISDIR(m) (((m) & _S_IFMT) == _S_IFDIR)
#define S_ISREG(m) (((m) & _S_IFMT) == _S_IFREG)

/* Windows doesn't have memset_s in the C11 annex K sense.
   Provide a compatible shim using SecureZeroMemory. */
#define __STDC_WANT_LIB_EXT1__ 1
#ifndef memset_s
#define memset_s(dest, destsz, ch, count) \
  (SecureZeroMemory((dest), (count)), 0)
#endif

/* POSIX file descriptor constants */
#ifndef STDIN_FILENO
#define STDIN_FILENO 0
#endif
#ifndef STDOUT_FILENO
#define STDOUT_FILENO 1
#endif
#ifndef STDERR_FILENO
#define STDERR_FILENO 2
#endif
/* #undef HAVE_DECL_MLOCKALL */

/* Defined if we default to host local appdata paths on Windows */
#define ENABLE_LOCAL_APPDATA 1

/* Compile with Android specific features enabled */
/* #undef USE_ANDROID */

/* Compile without relay/dirauth modules */
#define HAVE_MODULE_DIRAUTH 1
#define HAVE_MODULE_DIRCACHE 1
/* #undef HAVE_MODULE_POW */
#define HAVE_MODULE_RELAY 1

/* Defined if we should use an internal curve25519_donna implementation */
#define USE_CURVE25519_DONNA 1
/* #undef USE_CURVE25519_NACL */

/* disable openssl deprecated-function warnings */
#define OPENSSL_SUPPRESS_DEPRECATED 1

/* Package info */
#define PACKAGE "tor"
#define PACKAGE_BUGREPORT ""
#define PACKAGE_NAME "tor"
#define PACKAGE_STRING "tor 0.4.8.13"
#define PACKAGE_TARNAME "tor"
#define PACKAGE_URL ""
#define PACKAGE_VERSION "0.4.8.13"

/* Define to 1 iff right-shifting a negative value performs sign-extension */
#define RSHIFT_DOES_SIGN_EXTEND 1

/* Sizes for x86_64 Windows (LLP64: long is 4 bytes!) */
#define SIZEOF_CELL_T 0
#define SIZEOF_CHAR 1
#define SIZEOF_INT 4
#define SIZEOF_LONG 4
#define SIZEOF_LONG_LONG 8
#define SIZEOF_PID_T 4
#define SIZEOF_SHA_CTX 96
#define SIZEOF_SHORT 2
#define SIZEOF_SIZE_T 8
#define SIZEOF_SOCKLEN_T 4
#define SIZEOF_TIME_T 8
#define SIZEOF_UNSIGNED_INT 4
#define SIZEOF_VOID_P 8
#define SIZEOF___INT64 8

/* tor's sourcedir directory */
#define SRCDIR ""

/* Set to 1 if we can compile a simple stdatomic example. */
#define STDATOMIC_WORKS 1

#define STDC_HEADERS 1

/* Define to 1 iff memset(0) sets pointers to NULL */
#define NULL_REP_IS_ZERO_BYTES 1

/* Define to 1 iff malloc(0) returns a pointer */
#define MALLOC_ZERO_WORKS 1

/* Version number of package */
#define VERSION "0.4.8.13"

/* Define to 1 iff we represent negative integers with two's complement */
#define USING_TWOS_COMPLEMENT 1

#ifdef _WIN32
#ifndef WINVER
#define WINVER 0x0600
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN 1
#endif
#endif

/* clang-cl doesn't define MSVC SAL intrinsic-availability macros.
   Define them to evaluate to 0 so EVAL_DEFINE() in hashx/program_exec.c
   skips the MSVC-specific paths (the __SIZEOF_INT128__ path is used instead). */
#if defined(__clang__) && defined(_MSC_VER)
#ifndef __MACHINEARM64_X64
#define __MACHINEARM64_X64(x) 0
#endif
#ifndef __MACHINEX64
#define __MACHINEX64(x) 0
#endif
#endif

/* Prevent wincrypt.h from being included (X509_NAME conflicts with BoringSSL).
   Must be defined before any windows.h inclusion. */
#ifndef NOCRYPT
#define NOCRYPT 1
#endif

/* Include winsock2 early so Tor files get struct timeval etc.
   NOCRYPT above prevents wincrypt.h's X509_NAME macro. */
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <basetsd.h>
#ifndef _SSIZE_T_DEFINED
#define _SSIZE_T_DEFINED
typedef SSIZE_T ssize_t;
#endif
#endif

/* wincrypt.h defines X509_NAME as ((LPCSTR) 7) which conflicts with
   BoringSSL's typedef struct X509_name_st X509_NAME.  Undefine it here
   so that all Tor .c files (which force-include this header first via
   /FI orconfig.h) see the BoringSSL definition instead. */
#ifdef X509_NAME
#undef X509_NAME
#endif

#endif /* ORCONFIG_H_WIN_ */
