#!/bin/sh
# The keys in kernel/update-keys, with the rules of rx/update_check.c: rx/keys-test.sh <eta-protocol's common folder>
# An update signed with a key from this list is taken, one with any other key isn't. The private keys come as 64 hex digits in
# KEY_CURRENT (βETA OS's releases) and KEY_CI (the releases made by CI). Shows only public halves.   SPDX-License-Identifier: MIT
set -eu
p=$1 list=${KEYS:-kernel/update-keys} bad=0
for n in KEY_CURRENT KEY_CI; do eval "[ -n \"\${$n:-}\" ]" || { echo "::error::$n is empty: its secret is missing"; bad=1; }; done
[ $bad = 0 ] || exit 1
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
e=eta-update; i="-I$e/common -I$p -I$e/third_party/monocypher -I$e/third_party/sha-2 -Irx"
s="$e/common/eta_update.c $e/third_party/monocypher/monocypher.c $e/third_party/monocypher/monocypher-ed25519.c $e/third_party/sha-2/sha-256.c"
# shellcheck disable=SC2086
cc -O2 -std=c11 $i $s $e/tools/eta-mkupdate.c -o "$d/mk"
cat >"$d/take.c" <<'C'
#include "update_shared.h"
#include <stdio.h>
int update_check(const uint8_t header[ETA_UPD_HDR], eta_update *u);
int main(void)
{
    uint8_t h[ETA_UPD_HDR]; eta_update u;
    if (fread(h, 1, sizeof h, stdin) != sizeof h) return 99;
    return -update_check(h, &u);   /* 0: taken. 2: another key */
}
C
keys=$(grep -v '^#' "$list" | sed 's/../0x&,/g; s/^/{/; s/$/},/' | tr -d '\n')   # as kernel/build.sh
# shellcheck disable=SC2086
cc -O2 -std=c11 -Wall -Wextra $i -DVERSION='"1.0.0"' "-DUPDATE_KEYS=$keys" "$d/take.c" rx/update_check.c $s -o "$d/take"
head -c 100000 /dev/urandom >"$d/system"
try() {   # try <what> <private key> <the answer wanted>: a signed update, only here
    public=$(ETA_UPDATE_KEY=$2 "$d/mk" --public)
    rm -f "$d/u"; ETA_UPDATE_KEY=$2 "$d/mk" --system beta-os --board pi4 --version 1.0.1 --previous 1.0.0 "$d/system" "$d/u"
    r=0; "$d/take" <"$d/u" || r=$?
    if [ $r = "$3" ]; then echo "ok: $1: key $(echo "$public" | cut -c1-16), answer $r"
    else echo "::error::$1: answer $r, not $3. Its public key is $public"; bad=1; fi
}
try "current key, taken" "$KEY_CURRENT" 0
try "CI key, taken" "$KEY_CI" 0
try "a key that isn't in the list, refused" "$(od -An -N32 -tx1 /dev/urandom | tr -d ' \n')" 2
exit $bad
