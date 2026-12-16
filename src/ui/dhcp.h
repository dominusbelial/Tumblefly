// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_DHCP_H
#define TUMBLEFLY_DHCP_H
#include <stdbool.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stddef.h>

enum { DHCP_IFACE=16, DHCP_SSID=129 }; // Linux IFNAMSIZ, 32 escaped octets
#define DHCP_UNAVAILABLE "AUTOMATIC RENEW NOT AVAILABLE - TURN WI-FI OFF AND ON"

#ifdef TRANSFER_TEST
typedef struct {
    int pid;
    const char *exe, *args;
    size_t size;
    uint64_t start;
    bool nonroot;
} DhcpProcess;
typedef struct {
    bool root, sockets, packaged, timeout, vanish, replace;
    const char *status;
    int carrier, reads, queries, signals, target[8], sent[8];
    DhcpProcess proc[10];
} DhcpFake;
#endif

typedef struct {
    char iface[DHCP_IFACE];
    uint32_t ip, now;
    bool manual;
} DhcpRequest;

typedef struct {
    int pid;
    uint64_t start;
} DhcpClient;

typedef struct {
    char iface[DHCP_IFACE], ssid[DHCP_SSID];
    DhcpClient client;
    uint32_t carrier, changed, ip;
    bool known, pending;
} Lease;

typedef struct {
    Lease lease;
    uint32_t asked;
    bool limited, awaiting;
    DhcpRequest request;
    const char *message;
    atomic_bool done, cancel;
#ifdef TRANSFER_TEST
    DhcpFake *fake;
#endif
} Dhcp;

bool dhcp_supported(Dhcp *d);
const char *dhcp_check(Dhcp *d);
#endif
