#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# No host network or mounts. Switch the peer of wlan0 between two LANs.
set -eu
mkdir -p build
export BUILDX_CONFIG="$PWD/build/buildx"
docker build -q -t tumblefly-dhcp -f - src/ui <<'IMAGE'
FROM tumblefly-desktop AS build
COPY dhcp.c dhcp.h ./
RUN gcc -O2 -Wall -Wextra -static -DBRICK dhcp.c -x c -o /check - <<'C'
#include "dhcp.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>
int main(void) {
    Dhcp d={.request={.iface="wlan0",.ip=1}};
    assert(!dhcp_check(&d) && d.lease.client.pid && d.lease.known);
    printf("Tracking udhcpc PID %d, carrier_changes=%u\n",d.lease.client.pid,d.lease.carrier);
    fflush(stdout);
    assert(getchar()=='B');
    d.request.now=2000;
    assert(!dhcp_check(&d) && d.lease.pending);
    assert(getchar()=='R');
    d.request.now+=7000;
    const char *msg=dhcp_check(&d);
    assert(msg && !strcmp(msg,"NEW NETWORK - ASKING FOR ADDRESS"));
    puts(msg);
}
C
FROM busybox:1.27.2@sha256:bbc3a03235220b170ba48a157dd097dd1379299370e1ed99ce976df0355d24f0 AS bb
FROM alpine:3.20
COPY --from=bb /bin/busybox /old/busybox
COPY --from=bb /bin/busybox /usr/sbin/udhcpc
COPY --from=build /check /check
IMAGE
# Empty socket directory exercises the missing-STATUS fallback.
docker run --rm -i --network none --cap-add NET_ADMIN --tmpfs /etc/wifi/sockets tumblefly-dhcp sh -eu <<'TEST'
/old/busybox | head -1
cd /tmp
# BusyBox ip chooses the peer name automatically.
pair() {
    ip link add "$1" type veth
    ip link set veth0 name "$2"
    ip link set "$1" up
    ip link set "$2" up
}
for lan in 1 2; do
    brctl addbr "lan$lan"
    ip link set "lan$lan" up
    pair "srv$lan" "port$lan"
    brctl addif "lan$lan" "port$lan"
    ip addr add "10.47.$lan.1/24" dev "srv$lan"
    touch "leases$lan"
    cat >"server$lan" <<CONF
interface srv$lan
start 10.47.$lan.100
end 10.47.$lan.109
max_leases 10
lease_file /tmp/leases$lan
pidfile /tmp/server$lan.pid
option subnet 255.255.255.0
option lease 3600
CONF
    /old/busybox udhcpd -f -a 50 "server$lan" &
done
pair wlan0 uplink
brctl addif lan1 uplink
cat > event <<'SCRIPT'
#!/bin/sh
set -eu
case "$1" in
    deconfig) ifconfig "$interface" 0.0.0.0 ;;
    bound|renew) ifconfig "$interface" "$ip" netmask "$subnet" ;;
esac
echo "$1 ${ip:-}"
SCRIPT
chmod +x event
address() { ip -4 addr show dev wlan0 | awk '/inet /{print $2}'; }
wait_for() {
    for i in $(seq 1 100); do
        if [ "$(address)" = "$1" ]; then return; fi
        sleep .02
    done
    echo "Expected $1, got $(address)"
    exit 1
}
sleep .3
/usr/sbin/udhcpc -f -i wlan0 -s /tmp/event &
client=$!
wait_for 10.47.1.100/24
echo "LAN A: PID $client, $(address)"
mkfifo trigger
LD_LIBRARY_PATH=/usr/trimui/lib: /check <trigger >result &
check=$!
exec 3>trigger
for i in $(seq 1 100); do
    if [ -s result ]; then break; fi
    sleep .02
done
grep "Tracking udhcpc PID $client," result
ip link set uplink down
brctl delif lan1 uplink
brctl addif lan2 uplink
ip link set uplink up
printf B >&3
sleep 7
echo "LAN B after 7s: PID $client, $(address), carrier_changes=$(cat /sys/class/net/wlan0/carrier_changes)"
test "$(address)" = 10.47.1.100/24
read -r start _ </proc/uptime
echo 'Sending USR2, then USR1 after 5 ms'
printf R >&3
wait "$check"
tail -1 result
test -z "$(find /tmp -name 'tumblefly-*')"
wait_for 10.47.2.100/24
read -r end _ </proc/uptime
kill -0 "$client"
echo "LAN B: PID $client, $(address)"
awk -v a="$start" -v b="$end" 'BEGIN {printf "New address in %.2f seconds\n", b-a; exit (b-a>2)}'
TEST
