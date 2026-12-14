#ifndef VITA_IFADDRS_H
#define VITA_IFADDRS_H

#include <sys/socket.h>
#include <netinet/in.h>

#ifdef __cplusplus
extern "C" {
#endif

struct ifaddrs {
    struct ifaddrs  *ifa_next;
    char            *ifa_name;
    unsigned int     ifa_flags;
    struct sockaddr *ifa_addr;
    struct sockaddr *ifa_netmask;
    union {
        struct sockaddr *ifu_broadaddr;
        struct sockaddr *ifu_dstaddr;
    } ifa_ifu;
    void            *ifa_data;
};

#ifndef ifa_broadaddr
#define ifa_broadaddr ifa_ifu.ifu_broadaddr
#endif

#ifndef ifa_dstaddr
#define ifa_dstaddr ifa_ifu.ifu_dstaddr
#endif

static inline int getifaddrs(struct ifaddrs **ifap)
{
    if (ifap) *ifap = 0;
    return -1;
}

static inline void freeifaddrs(struct ifaddrs *ifa)
{
    (void)ifa;
}

#ifdef __cplusplus
}
#endif

#endif
