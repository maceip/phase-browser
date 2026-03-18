/* evconfig-private.h — platform-conditional for libevent 2.1.12-stable */
#ifndef EVCONFIG_PRIVATE_H_INCLUDED_
#define EVCONFIG_PRIVATE_H_INCLUDED_

#if defined(_WIN32)

/* Windows: no epoll, no eventfd, no sendfile, etc. */

#else
/* Linux / Android */
#define EVENT__HAVE_EPOLL 1
#define EVENT__HAVE_EPOLL_CREATE1 1
#define EVENT__HAVE_EVENTFD 1
#define EVENT__HAVE_CLOCK_GETTIME 1
#define EVENT__HAVE_TIMERFD_CREATE 1
#define EVENT__HAVE_PIPE2 1
#define EVENT__HAVE_SENDFILE 1
#define EVENT__HAVE_MMAP 1
#define EVENT__HAVE_SYS_MMAN_H 1
#define EVENT__HAVE_SYS_SENDFILE_H 1
#define EVENT__HAVE_NETINET_IN_H 1
#define EVENT__HAVE_SYS_UN_H 1
#define EVENT__HAVE_GETIFADDRS 1
#define EVENT__HAVE_IFADDRS_H 1
#define EVENT__HAVE_ARC4RANDOM 1
#define EVENT__HAVE_ARC4RANDOM_BUF 1
#define EVENT__HAVE_GETRANDOM 1
#define EVENT__HAVE_SYS_RANDOM_H 1
#endif

#endif
