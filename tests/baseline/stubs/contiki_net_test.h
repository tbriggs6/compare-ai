/*
 * Minimal contiki-net stubs for host-based unit tests.
 * Do not use in production firmware.
 */
#ifndef CONTIKI_NET_TEST_H
#define CONTIKI_NET_TEST_H

#include <stdint.h>
#include <string.h>

typedef struct {
	uint16_t u16[8];
} uip_ip6addr_t;

typedef uip_ip6addr_t uip_ipaddr_t;

static inline int uip_ipaddr_cmp(const uip_ipaddr_t *a, const uip_ipaddr_t *b) {
	return memcmp(a->u16, b->u16, sizeof(a->u16));
}

/* Stub: parse "fd00::1" into addr (simplified) */
static inline void uiplib_ip6addrconv(const char *s, uip_ip6addr_t *addr) {
	(void)s;
	memset(addr, 0, sizeof(*addr));
	addr->u16[7] = 1; /* last 16 bits = 1 */
}

#ifndef LOG_6ADDR
#define LOG_6ADDR(level, addr) (void)(level), (void)(addr)
#endif

#endif /* CONTIKI_NET_TEST_H */
