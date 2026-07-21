#!/usr/bin/env bash
# Demo per il Portable CAN Bus Sniffer: attiva can0 a 500 kbps e apre un
# menu per inviare frame di test o messaggi di testo (ID riservato 0x700).
# Va lanciato in un terminale vero (serve la password sudo per attivare
# l'interfaccia CAN): ./scripts/can_demo.sh

set -euo pipefail

IFACE="can0"
BITRATE=500000
TEXT_ID="700"

for cmd in ip cansend; do
    if ! command -v "$cmd" >/dev/null 2>&1; then
        echo "Errore: comando '$cmd' non trovato (serve can-utils)." >&2
        exit 1
    fi
done

bring_up() {
    echo "Attivo $IFACE a ${BITRATE} bps..."
    sudo ip link set "$IFACE" down 2>/dev/null || true
    sudo ip link set "$IFACE" type can bitrate "$BITRATE"
    sudo ip link set "$IFACE" up
    ip -details link show "$IFACE" | grep bitrate
}

send_random() {
    local id
    id=$(printf '%03X' $((RANDOM % 2048)))
    if [ "$id" = "$TEXT_ID" ]; then
        id=$(printf '%03X' $(((RANDOM % 2047) + 1)))
    fi

    local dlc=$((RANDOM % 8 + 1))
    local data=""
    for ((i = 0; i < dlc; i++)); do
        data+=$(printf '%02X' $((RANDOM % 256)))
    done

    echo "-> cansend $IFACE ${id}#${data}"
    cansend "$IFACE" "${id}#${data}"
}

send_text() {
    local msg
    read -rp "Messaggio da inviare (max 16 caratteri, l'LCD ha una sola riga da 16): " msg
    if [ -z "$msg" ]; then
        echo "Messaggio vuoto, annullato."
        return
    fi
    if [ "${#msg}" -gt 16 ]; then
        echo "Messaggio troppo lungo (${#msg} char): l'LCD mostra solo gli ultimi 16, troncato."
        msg="${msg:0:16}"
    fi

    local len=${#msg}
    for ((i = 0; i < len; i += 8)); do
        local chunk="${msg:i:8}"
        local hex=""
        for ((j = 0; j < ${#chunk}; j++)); do
            hex+=$(printf '%02X' "'${chunk:j:1}")
        done
        echo "-> cansend $IFACE ${TEXT_ID}#${hex}   (\"$chunk\")"
        cansend "$IFACE" "${TEXT_ID}#${hex}"
        sleep 1.2
    done
}

menu() {
    while true; do
        echo
        echo "=== CAN Bus Sniffer - demo ==="
        echo "1) Invia frame di test (ID e dati casuali)"
        echo "2) Invia messaggio di testo"
        echo "3) Esci"
        read -rp "Scelta: " choice
        case "$choice" in
            1) send_random ;;
            2) send_text ;;
            3) exit 0 ;;
            *) echo "Scelta non valida." ;;
        esac
    done
}

bring_up
menu
