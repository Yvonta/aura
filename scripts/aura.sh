#!/bin/sh
if [ -f /etc/yvonta/aura.conf ]; then
    set -a
    . /etc/yvonta/aura.conf
    set +a
fi

exec /usr/bin/aura-bin "$@"
