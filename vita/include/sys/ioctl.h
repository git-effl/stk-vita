#ifndef VITA_SYS_IOCTL_H
#define VITA_SYS_IOCTL_H

#define FIONBIO 0x5421
#define FIONREAD 0x541B
#define SIOCGIFCONF 0x8912
#define SIOCGIFFLAGS 0x8913
#define SIOCGIFADDR 0x8915
#define SIOCGIFNETMASK 0x891B

static inline int ioctl(int fd, unsigned long request, ...)
{
    (void)fd; (void)request;
    return -1;
}

#endif
