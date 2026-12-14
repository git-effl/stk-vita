#ifndef VITA_RESOLV_H
#define VITA_RESOLV_H

#include <stddef.h>
#include <arpa/nameser_compat.h>

#define T_TXT 16

typedef struct { int unused; } ns_msg;
typedef struct { int unused; } ns_rr;
typedef enum { ns_s_an = 1 } ns_sect;

#ifdef __cplusplus
extern "C" {
#endif

static inline int res_query(const char *dname, int cl, int type, unsigned char *answer, int anslen)
{
    (void)dname; (void)cl; (void)type; (void)answer; (void)anslen;
    return -1;
}

static inline int dn_skipname(const unsigned char *comp_dn, const unsigned char *eom)
{
    (void)comp_dn; (void)eom;
    return -1;
}

static inline int ns_name_uncompress(const unsigned char *msg, const unsigned char *eom,
                                     const unsigned char *comp_dn, char *exp_dn, size_t length)
{
    (void)msg; (void)eom; (void)comp_dn; (void)exp_dn; (void)length;
    return -1;
}

static inline uint16_t ns_get16(const unsigned char *src)
{
    return (uint16_t)((src[0] << 8) | src[1]);
}

static inline int ns_initparse(const unsigned char *msg, int msglen, ns_msg *handle)
{
    (void)msg; (void)msglen; (void)handle;
    return -1;
}

static inline unsigned ns_msg_count(ns_msg handle, ns_sect section)
{
    (void)handle; (void)section;
    return 0;
}

static inline int ns_parserr(ns_msg *handle, ns_sect section, int rrnum, ns_rr *rr)
{
    (void)handle; (void)section; (void)rrnum; (void)rr;
    return -1;
}

static inline const unsigned char *ns_rr_rdata(ns_rr rr)
{
    (void)rr;
    return (const unsigned char *)"";
}

#ifdef __cplusplus
}
#endif

#endif
