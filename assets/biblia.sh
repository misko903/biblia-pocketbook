#!/bin/sh
# One package for every reader: RK3566 has hard-float libraries, the older chips soft-float ones. A program whose
# libraries do not load cannot even answer --check.
own=/mnt/ext1/applications/biblia
if [ -e /lib/ld-linux-armhf.so.3 ] && "$own/biblia-rk3566" --check 2>/dev/null; then
    exec "$own/biblia-rk3566" "$@"
fi
exec "$own/biblia-allwinner" "$@"
