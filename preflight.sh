#!/bin/sh
set -eu
fail() { echo "STOP: $*" >&2; exit 1; }
board=rockchip,rk3588-orangepi-5-plus
env=/boot/orangepiEnv.txt
dtb=/boot/dtb/rockchip/rk3588-orangepi-5-plus.dtb
blue=/gpio-leds/blue_led@1
tr '\000' '\n' </proc/device-tree/compatible | grep -Fxq "$board" || fail "Unexpected live board"
grep -Fxq 'fdtfile=rockchip/rk3588-orangepi-5-plus.dtb' "$env" || fail "Unexpected fdtfile"
grep -q user_overlays /boot/boot.cmd || fail "Check boot.cmd"
grep -q overlay-user /boot/boot.cmd || fail "Check overlay directory"
[ -r "$dtb" ] || fail "Cannot read $dtb"
fdtget -t s "$dtb" / compatible | tr ' ' '\n' | grep -Fxq "$board" || fail "Unexpected base DTB"
[ "$(fdtget -t s "$dtb" "$blue" label)" = blue_led ] || fail "Unexpected LED node"
gpio=$(fdtget -t s "$dtb" /__symbols__ gpio3) || fail "No gpio3 symbol"
ph=$(fdtget -t u "$dtb" "$gpio" phandle) || fail "Missing GPIO phandle"
expected="$ph 6 0"
[ "$(fdtget -t u "$dtb" "$blue" gpios)" = "$expected" ] || fail "Blue LED wiring differs"
tmp=$(mktemp)
trap 'rm -f "$tmp"' EXIT
fdtoverlay -i "$dtb" -o "$tmp" opi5p-led.dtbo || fail "Cannot merge overlay"
[ "$(fdtget -t s "$tmp" "$blue" status)" = disabled ] || fail "Blue LED still claimed"
[ "$(fdtget -t u "$tmp" /opi5p-led-ioctl led-gpios)" = "$expected" ] || fail "GPIO mismatch"
echo "Base DTB and overlay agree on GPIO3_A6. Other boot overlays were not checked."
grep -E '^(user_overlays|overlays)=' "$env" || :
