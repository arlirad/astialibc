#pragma once

#include <astia/api/aio.h>

#include <sys/types.h>
#include <sys/uio.h>

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef unsigned int   socklen_t;
typedef unsigned short sa_family_t;

/* The address-family, socket-type and socket-option constants come from the
   ABI header, the same way the rest of the port does; redefining them here
   made every caller that includes both headers fail on duplicate
   enumerators (AF_UNSPEC and friends).  Only the names the ABI header does
   not spell out yet stay local. */
enum { SOCK_RDM = 4, SCM_RIGHTS = 1, SCM_CREDENTIALS = 2 };

#ifndef SOCK_NONBLOCK
#define SOCK_NONBLOCK 0x800
#endif
#ifndef SOCK_CLOEXEC
#define SOCK_CLOEXEC 0x80000
#endif

#define AF_MAX 46

#define AF_UNIX AF_LOCAL

#define PF_UNSPEC AF_UNSPEC
#define PF_LOCAL AF_LOCAL
#define PF_UNIX AF_UNIX
#define PF_INET AF_INET
#define PF_INET6 AF_INET6
#define PF_NETLINK AF_NETLINK
#define PF_PACKET AF_PACKET

#define SOMAXCONN 128

#define SO_REUSEADDR 2
#define SO_ERROR 4
#define SO_DONTROUTE 5
#define SO_BROADCAST 6
#define SO_KEEPALIVE 9
#define SO_OOBINLINE 10
#define SO_LINGER 13
#define SO_REUSEPORT 15
#define SO_PEERCRED 17
#define SO_RCVTIMEO 20
#define SO_SNDTIMEO 21
#define SO_ACCEPTCONN 30

struct linger {
    int l_onoff;
    int l_linger;
};

/* Peer process credentials returned by getsockopt(SO_PEERCRED), captured when
 * the connection was established.  Same layout as Linux's struct ucred. */
struct ucred {
    pid_t pid;
    uid_t uid;
    gid_t gid;
};

#define MSG_OOB 0x01
#define MSG_PEEK 0x02
#define MSG_DONTROUTE 0x04
#define MSG_CTRUNC 0x08
#define MSG_TRUNC 0x20
#define MSG_DONTWAIT 0x40
#define MSG_EOR 0x80
#define MSG_WAITALL 0x100
#define MSG_NOSIGNAL 0x4000
#define MSG_CMSG_CLOEXEC 0x40000000

struct sockaddr {
    unsigned short sa_family;
    char           sa_data[14];
};

struct sockaddr_storage {
    __attribute__((aligned(8))) sa_family_t ss_family;
    unsigned char                           __ss_padding[126];
};

struct cmsghdr {
    /* 64-bit on every target: the kernel ABI struct astia_cmsghdr keeps a
     * uint64_t length so the ancillary layout is identical on ILP32. */
    unsigned long long cmsg_len;
    int                cmsg_level;
    int                cmsg_type;
};

struct msghdr {
    void*         msg_name;
    socklen_t     msg_namelen;
    struct iovec* msg_iov;
    size_t        msg_iovlen;
    void*         msg_control;
    size_t        msg_controllen;
    int           msg_flags;
};

#define CMSG_ALIGN(len) (((len) + 7) & ~7)
#define CMSG_DATA(cmsg) ((unsigned char*) ((struct cmsghdr*) (cmsg) + 1))
#define CMSG_SPACE(len) (CMSG_ALIGN(sizeof(struct cmsghdr)) + CMSG_ALIGN(len))
#define CMSG_LEN(len) (CMSG_ALIGN(sizeof(struct cmsghdr)) + (len))
#define CMSG_FIRSTHDR(msg)                           \
    ((msg)->msg_controllen >= sizeof(struct cmsghdr) \
         ? (struct cmsghdr*) (msg)->msg_control      \
         : (struct cmsghdr*) 0)
#define CMSG_NXTHDR(msg, cmsg)                                                    \
    ((cmsg) == (struct cmsghdr*) 0                                                \
         ? CMSG_FIRSTHDR(msg)                                                     \
         : (((unsigned char*) (cmsg) + CMSG_ALIGN((cmsg)->cmsg_len) +             \
             CMSG_ALIGN(sizeof(struct cmsghdr))) >                                \
                    ((unsigned char*) (msg)->msg_control + (msg)->msg_controllen) \
                ? (struct cmsghdr*) 0                                             \
                : (struct cmsghdr*) ((unsigned char*) (cmsg) +                    \
                                     CMSG_ALIGN((cmsg)->cmsg_len))))

int  socket(int, int, int);
int  getsockopt(int, int, int, void*, socklen_t*);
int  setsockopt(int, int, int, const void*, socklen_t);
int  getsockname(int, struct sockaddr*, socklen_t*);
int  getpeername(int, struct sockaddr*, socklen_t*);
int  bind(int, const struct sockaddr*, socklen_t);
int  listen(int, int);
int  accept(int, struct sockaddr*, socklen_t*);
int  connect(int, const struct sockaddr*, socklen_t);
int  socketpair(int, int, int, int[2]);
int  shutdown(int, int);
long send(int, const void*, unsigned long, int);
long recv(int, void*, unsigned long, int);
long sendto(int, const void*, unsigned long, int, const struct sockaddr*, unsigned int);
long recvfrom(int, void*, unsigned long, int, struct sockaddr*, unsigned int*);
long sendmsg(int, const struct msghdr*, int);
long recvmsg(int, struct msghdr*, int);
#ifdef __cplusplus
}
#endif
