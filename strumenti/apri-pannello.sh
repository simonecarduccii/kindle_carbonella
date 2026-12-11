#!/bin/sh
# Controlla il Kindle e apre il pannello al massimo una volta per ogni collegamento.
set -u
KINDLE_IP=192.168.15.244
PANNELLO_URL=http://127.0.0.1:8770
INTERVALLO=${INTERVALLO:-30}
collegato=no
ciclo=0
while :; do
    if ping -c 1 -t 3 "$KINDLE_IP" >/dev/null 2>&1; then
        if [ "$collegato" = no ]; then
            if curl --silent --show-error --fail --max-time 2 "$PANNELLO_URL/" >/dev/null 2>&1; then
                open "$PANNELLO_URL"
                collegato=si
            fi
        fi
    else
        collegato=no
    fi
    ciclo=$((ciclo + 1))
    if [ "${MAX_CICLI:-0}" -gt 0 ] && [ "$ciclo" -ge "$MAX_CICLI" ]; then exit 0; fi
    sleep "$INTERVALLO"
done
