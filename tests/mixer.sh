#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Exercise the launcher with no host mixer, sysfs or shared stay-awake file.
set -eu
sh -n app/launch.sh
mkdir -p build
dir=$(mktemp -d "$PWD/build/mixer.XXXXXX")
trap 'rm -rf "$dir"' 0
sed -e 's|^cpufreq=.*|cpufreq=./cpu|' -e 's|/tmp/stay_awake|./stay_awake|g' app/launch.sh > "$dir/launch.sh"
mkdir "$dir/bin"
for tool in dirname cat rm sed; do ln -s "$(command -v "$tool")" "$dir/bin/$tool"; done
cat > "$dir/tumblefly" <<'APP'
#!/bin/sh
echo "running $(cat value)" >> events
exit 7
APP
cat > "$dir/bin/amixer" <<'FAKE'
#!/bin/sh
[ "$1 $2 $4" = "-c 0 name='MIC1 gain volume'" ] || exit 2
case "$3" in
    cget)
        echo read >> events
        echo "numid=39,iface=MIXER,name='MIC1 gain volume'"
        echo "  ; type=INTEGER,access=rw------,values=1,min=0,max=31,step=0"
        echo "  : values=$(cat value)"
        [ "$SCENARIO" != missing ] ;;
    cset)
        echo "set $5" >> events
        [ "$SCENARIO" != readonly ] || exit 1
        echo "$5" > value ;;
    *) exit 2 ;;
esac
FAKE
chmod +x "$dir/tumblefly" "$dir/bin/amixer"
check_launch() {
    printf '%s\n' "$2" > "$dir/value"
    : > "$dir/events"
    SCENARIO="$1" PATH="$dir/bin" /bin/sh "$dir/launch.sh"
    [ "$(cat "$dir/value")" = "$2" ]
    [ "$(cat "$dir/events")" = "$(printf '%b' "$3")" ]
    echo "$1 passed"
}
check_launch normal 18 'read\nset 10\nrunning 10\nset 18'
check_launch zero 0 'read\nset 10\nrunning 10\nset 0'
check_launch missing 19 'read\nrunning 19'
check_launch malformed 12,12 'read\nrunning 12,12'
check_launch readonly 21 'read\nset 10\nrunning 21\nset 21'
rm "$dir/bin/amixer"
check_launch absent 14 'running 14'
