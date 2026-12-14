#ifndef VITA_NAMESER_COMPAT_H
#define VITA_NAMESER_COMPAT_H

#include <stdint.h>

#define C_IN 1
#define T_SRV 33
#define RRFIXEDSZ 10

typedef struct {
    unsigned id :16;
    unsigned rd :1;
    unsigned tc :1;
    unsigned aa :1;
    unsigned opcode :4;
    unsigned qr :1;
    unsigned rcode :4;
    unsigned cd :1;
    unsigned ad :1;
    unsigned unused :1;
    unsigned ra :1;
    unsigned qdcount :16;
    unsigned ancount :16;
    unsigned nscount :16;
    unsigned arcount :16;
} HEADER;

#endif
