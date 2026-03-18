/* orconfig.h — generated for Android (aarch64) cross-compilation */
/* Based on ./configure --disable-unittests --disable-system-torrc
   --disable-seccomp --disable-systemd --disable-lzma --disable-zstd
   --disable-asciidoc on Linux x86_64, adapted for Android aarch64 */

#ifndef ORCONFIG_H
#define ORCONFIG_H

#define APPROX_RELEASE_DATE "2024-10-24"
#define BUILDDIR "."
#define CONFDIR ""
#define DISABLE_SYSTEM_TORRC 1
#define DOUBLE_0_REP_IS_ZERO_BYTES 1
#define ENABLE_OPENSSL 1
#define ENABLE_ZSTD_ADVANCED_APIS 0
#define EQUIX_STATIC 1
#define FLEXIBLE_ARRAY_MEMBER
#define HASHX_SIZE 8
#define HASHX_STATIC 1

#define HAVE_ACCEPT4 1
#define HAVE_ARPA_INET_H 1
#define HAVE_ATTR_FALLTHROUGH 1
#define HAVE_CLOCK_GETTIME 1
#define HAVE_DECL_MLOCKALL 1
#define HAVE_ERRNO_H 1
#define HAVE_EVDNS_BASE_GET_NAMESERVER_ADDR 1
#define HAVE_EVENT2_BUFFEREVENT_SSL_H 1
#define HAVE_EVENT2_DNS_H 1
#define HAVE_EVENT2_EVENT_H 1
#define HAVE_EVENTFD 1
#define HAVE_EVP_PBE_SCRYPT 1
#define HAVE_EVUTIL_SECURE_RNG_ADD_BYTES 1
#define HAVE_EVUTIL_SECURE_RNG_SET_URANDOM_DEVICE_FILE 1
#define HAVE_EXPLICIT_BZERO 1
#define HAVE_EXTERN_ENVIRON_DECLARED 1
#define HAVE_FCNTL_H 1
#define HAVE_FLOCK 1
#define HAVE_FSYNC 1
#define HAVE_FTIME 1
#define HAVE_GETADDRINFO 1
#define HAVE_GETENTROPY 1
#define HAVE_GETIFADDRS 1
#define HAVE_GETLINE 1
#define HAVE_GETRESGID 1
#define HAVE_GETRESUID 1
#define HAVE_GETRLIMIT 1
#define HAVE_GETTIMEOFDAY 1
/* #undef HAVE_GET_CURRENT_DIR_NAME */  /* not in Android NDK bionic */
#define HAVE_GMTIME_R 1
#define HAVE_GRP_H 1
#define HAVE_IFADDRS_H 1
#define HAVE_INET_ATON 1
#define HAVE_INTTYPES_H 1
#define HAVE_IOCTL 1
#define HAVE_KIST_SUPPORT 1
#define HAVE_LIMITS_H 1
#define HAVE_LINUX_IF_H 1
#define HAVE_LINUX_TYPES_H 1
#define HAVE_LOCALTIME_R 1
#define HAVE_MACRO__FUNCTION__ 1
#define HAVE_MACRO__func__ 1
#define HAVE_MADVISE 1
#define HAVE_MALLOC_H 1
#define HAVE_MEMMEM 1
#define HAVE_MLOCKALL 1
#define HAVE_MMAP 1
#define HAVE_MODULE_DIRAUTH 1
#define HAVE_MODULE_DIRCACHE 1
#define HAVE_MODULE_RELAY 1
#define HAVE_NETDB_H 1
#define HAVE_NETINET_IN_H 1
#define HAVE_NET_IF_H 1
#define HAVE_PIPE 1
#define HAVE_PIPE2 1
#define HAVE_PRCTL 1
#define HAVE_PTHREAD_CONDATTR_SETCLOCK 1
#define HAVE_PTHREAD_CREATE 1
#define HAVE_PTHREAD_H 1
#define HAVE_PWD_H 1
#define HAVE_RLIM_T 1
#define HAVE_SA_FAMILY_T 1
#define HAVE_SIGACTION 1
#define HAVE_SIGNAL_H 1
#define HAVE_SNPRINTF 1
#define HAVE_SOCKETPAIR 1
#define HAVE_SSIZE_T 1
#define HAVE_SSL_CIPHER_FIND 1
#define HAVE_SSL_CTX_SET_SECURITY_LEVEL 1
#define HAVE_SSL_GET_CLIENT_CIPHERS 1
#define HAVE_SSL_GET_CLIENT_RANDOM 1
#define HAVE_SSL_GET_SERVER_RANDOM 1
#define HAVE_SSL_SESSION_GET_MASTER_KEY 1
#define HAVE_STATVFS 1
#define HAVE_STDATOMIC_H 1
#define HAVE_STDINT_H 1
#define HAVE_STDIO_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRCASECMP 1
#define HAVE_STRINGS_H 1
#define HAVE_STRING_H 1
#define HAVE_STRNCASECMP 1
#define HAVE_STRNLEN 1
#define HAVE_STRPTIME 1
#define HAVE_STRTOK_R 1
#define HAVE_STRTOULL 1
#define HAVE_STRUCT_IN6_ADDR 1
#define HAVE_STRUCT_IN6_ADDR_S6_ADDR16 1
#define HAVE_STRUCT_IN6_ADDR_S6_ADDR32 1
#define HAVE_STRUCT_SOCKADDR_IN6 1
#define HAVE_STRUCT_TCP_INFO_TCPI_SND_MSS 1
#define HAVE_STRUCT_TCP_INFO_TCPI_UNACKED 1
#define HAVE_STRUCT_TIMEVAL_TV_SEC 1
#define HAVE_SYSCONF 1
#define HAVE_SYSLOG_H 1
#define HAVE_SYS_EVENTFD_H 1
#define HAVE_SYS_FCNTL_H 1
#define HAVE_SYS_FILE_H 1
#define HAVE_SYS_IOCTL_H 1
#define HAVE_SYS_MMAN_H 1
#define HAVE_SYS_PARAM_H 1
#define HAVE_SYS_PRCTL_H 1
#define HAVE_SYS_RANDOM_H 1
#define HAVE_SYS_RESOURCE_H 1
#define HAVE_SYS_SELECT_H 1
#define HAVE_SYS_SOCKET_H 1
#define HAVE_SYS_STATVFS_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_SYSCALL_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_SYS_UN_H 1
#define HAVE_SYS_WAIT_H 1
#define HAVE_TIMEGM 1
#define HAVE_TIME_H 1
#define HAVE_TLS_METHOD 1
#define HAVE_TRUNCATE 1
#define HAVE_UNAME 1
#define HAVE_UNISTD_H 1
#define HAVE_USLEEP 1
#define HAVE_U_CHAR 1
#define HAVE_VASPRINTF 1
#define HAVE_VSNPRINTF 1
#define HAVE_WCHAR_H 1

/* Android-specific differences from Linux x86_64 */
#define USE_ANDROID 1
/* No backtrace on Android NDK */
/* #undef HAVE_BACKTRACE */
/* #undef HAVE_BACKTRACE_SYMBOLS_FD */
/* #undef HAVE_EXECINFO_H */
/* No libcap on Android */
/* #undef HAVE_CAP_SET_PROC */
/* #undef HAVE_SYS_CAPABILITY_H */
/* #undef HAVE_LIBCAP */
/* No gnu libc version on Android (bionic) */
/* #undef HAVE_GNU_GET_LIBC_VERSION */
/* #undef HAVE_GNU_LIBC_VERSION_H */
/* No glob on older Android */
/* #undef HAVE_GLOB */
/* #undef HAVE_GLOB_H */
/* No ucontext on Android */
/* #undef HAVE_UCONTEXT_H */
/* #undef HAVE_SYS_UCONTEXT_H */
/* No strlcpy/strlcat in bionic <28 */
/* #undef HAVE_STRLCAT */
/* #undef HAVE_STRLCPY */
/* Android has getdelim */
#define HAVE_GETDELIM 1
/* No linux netfilter headers in NDK */
/* #undef HAVE_LINUX_NETFILTER_IPV4_H */
/* #undef HAVE_LINUX_NETFILTER_IPV6_IP6_TABLES_H */
/* No gethostbyname_r on Android */
/* #undef HAVE_GETHOSTBYNAME_R */
/* No readpassphrase */
/* #undef HAVE_READPASSPHRASE */
/* #undef HAVE_READPASSPHRASE_H */

/* Disabled features */
/* #undef HAVE_SECCOMP_H */
/* #undef HAVE_SYSTEMD */
/* #undef HAVE_SYSTEMD_209 */
/* #undef HAVE_LZMA */
/* #undef HAVE_ZSTD */
/* #undef HAVE_LIBSCRYPT_H */
/* #undef HAVE_LIBSCRYPT_SCRYPT */

/* Not on Android */
/* #undef USE_LIBSECCOMP */
/* #undef USE_TRANSPARENT */

#define LOGFACILITY LOG_DAEMON
#define MALLOC_ZERO_WORKS 1
#define NULL_REP_IS_ZERO_BYTES 1
#define OPENSSL_SUPPRESS_DEPRECATED 1
#define RSHIFT_DOES_SIGN_EXTEND 1
#define STDATOMIC_WORKS 1
#define USING_TWOS_COMPLEMENT 1
#define USE_CURVE25519_DONNA 1

/* Compiler info — needed by config.c */
#define COMPILER "clang"
#define COMPILER_VENDOR "clang"
#define COMPILER_VERSION ""
#define CONFIG_FLAGS ""

#define PACKAGE "tor"
#define PACKAGE_BUGREPORT ""
#define PACKAGE_NAME "tor"
#define PACKAGE_STRING "tor 0.4.8.13"
#define PACKAGE_TARNAME "tor"
#define PACKAGE_URL ""
#define PACKAGE_VERSION "0.4.8.13"
#define VERSION "0.4.8.13"

/* Sizes for aarch64 (LP64) */
#define SIZEOF_CELL_T 0
#define SIZEOF_CHAR 1
#define SIZEOF_INT 4
#define SIZEOF_LONG 8
#define SIZEOF_LONG_LONG 8
#define SIZEOF_PID_T 4
#define SIZEOF_SHORT 2
#define SIZEOF_SIZE_T 8
#define SIZEOF_SOCKLEN_T 4
#define SIZEOF_TIME_T 8
#define SIZEOF_UNSIGNED_INT 4
#define SIZEOF_VOID_P 8
#define SIZEOF___INT64 0
/* BoringSSL SHA_CTX size differs from OpenSSL */
#define SIZEOF_SHA_CTX 96

#define STDC_HEADERS 1

#ifndef _GNU_SOURCE
# define _GNU_SOURCE 1
#endif

/* PC_FROM_UCONTEXT not available on Android */
/* #undef PC_FROM_UCONTEXT */

#define SRCDIR "."
#define SHARE_DATADIR ""
#define LOCALSTATEDIR ""

#endif /* ORCONFIG_H */
