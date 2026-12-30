#!/bin/sh
# The update's rules on any computer, with a key made here and thrown away: rx/update-test.sh <eta-protocol's common folder>   SPDX-License-Identifier: MIT
set -eu
p=$1 d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
e=eta-update; i="-I$e/common -I$p -I$e/third_party/monocypher -I$e/third_party/sha-2"
s="$e/common/eta_update.c $e/third_party/monocypher/monocypher.c $e/third_party/monocypher/monocypher-ed25519.c $e/third_party/sha-2/sha-256.c"
cc -O2 -std=c11 $i $s $e/tools/eta-mkupdate.c -o "$d/mk"
(umask 077; od -An -N32 -tx1 /dev/urandom | tr -d ' \n' >"$d/key")
key=$("$d/mk" --public --key-fd 3 3<"$d/key" | sed 's/../0x&,/g')
head -c 3000001 /dev/urandom >"$d/system"
"$d/mk" --system beta-os --board pi4 --version 1.3.0 --any-version --key-fd 3 "$d/system" "$d/new" 3<"$d/key"
"$d/mk" --system beta-os --board pi4 --version 1.1.1 --any-version --key-fd 3 "$d/system" "$d/old" 3<"$d/key"
head -c 40000001 /dev/urandom >"$d/system"
"$d/mk" --system beta-os --board pi4 --version 1.4.0 --any-version --key-fd 3 "$d/system" "$d/large" 3<"$d/key"
cc -g -O1 -std=c11 -Wall -Wextra -fsanitize=address,undefined $i -DVERSION='"1.2.0-beta.1"' -DUPDATE_KEYS="{ $key }" \
    rx/update-test.c rx/update.c rx/update_check.c "$p/eta_proto.c" $s -o "$d/test"
"$d/test" "$d/new" "$d/old" "$d/large"
# the receiver's rules and the starter's own code together. FreeBSD's kenv.h isn't here, and says "not on trial"
echo 'enum { KENV_GET }; static int kenv(int a, const char *b, char *c, int d) { (void)a; (void)b; (void)c; (void)d; return 0; }' >"$d/kenv.h"
cc -g -O1 -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused-function -Wno-return-type -fsanitize=address,undefined -I"$d" $i -DVERSION='"1.2.0-beta.1"' -DUPDATE_KEYS="{ $key }" \
    kernel/broken-off-test.c rx/update.c rx/update_check.c "$p/eta_proto.c" $s -o "$d/broken"
truncate -s 1G "$d/card"; "$d/broken" "$d/large" "$d/new" "$d/card"
cc -g -std=c11 -Wall -Wextra -fsanitize=address,undefined rx/usb-error-test.c -o "$d/usb" && "$d/usb"
# what it says about itself: Lyte OS's eta.c with our patch
mkdir "$d/lyte-os"; cp -r "$p/../../rx" "$d/lyte-os/rx"; ln -s "$(cd "$p/.." && pwd)" "$d/lyte-os/eta-protocol"; patch -s -d "$d/lyte-os" -p1 <$e/lyte-os.patch
cc -g -O1 -std=c11 -Wall -Wextra -fsanitize=address,undefined -I"$d/lyte-os/rx" -I$e/common $i rx/caps-test.c "$d/lyte-os/rx/eta.c" "$p/eta_proto.c" "$p/eta_timeline.c" $s -lm -o "$d/caps"
"$d/caps"
