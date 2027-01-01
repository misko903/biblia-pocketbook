#!/bin/sh
own=/mnt/ext1/applications/biblia
# After an update *.old are the previous programs. All of them come back when a new one is missing or did not confirm its
# first start (it then deletes update.pending, see src/core/update.h).
back=
for f in biblia biblia-allwinner biblia-rk3566; do
    if [ -f "$own/$f.old" ] && [ ! -f "$own/$f" ]; then back=1; fi
done
if [ -z "$back" ] && [ -f "$own/biblia.old" ] && [ -f "$own/update.pending" ]; then
    if [ -f "$own/update.tried" ]; then back=1; else : > "$own/update.tried"; fi
fi
if [ -n "$back" ]; then
    for f in biblia-allwinner biblia-rk3566 biblia; do
        if [ -f "$own/$f.old" ]; then mv -f "$own/$f.old" "$own/$f"; fi
    done
    rm -f "$own/update.pending" "$own/update.tried"
fi
# Firmware 6.11 and newer refuses libinkview.so (executable stack) in other than its own applications.
export GLIBC_TUNABLES="${GLIBC_TUNABLES}${GLIBC_TUNABLES:+:}glibc.rtld.execstack=2"
exec "$own/biblia" "$@"
