#!/usr/bin/env bash
# Demo interattiva per il Portable CAN Bus Sniffer.
#
# Attiva can0 alla configurazione corretta (500 kbps, quella usata
# dall'Arduino) e offre un menu per inviare:
#   1) frame di test con ID e dati casuali
#   2) un messaggio di testo, spezzato in frame da 8 caratteri, che
#      l'Arduino riconosce (ID riservato 0x700, vedi can_frame.h) e
#      mostra come testo leggibile sull'LCD invece che in esadecimale
#
# Va lanciato in un terminale vero (serve la password sudo per attivare
# l'interfaccia CAN):
#   ./scripts/can_demo.sh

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
    read -rp "Messaggio da inviare (verra' spezzato ogni 8 caratteri): " msg
    if [ -z "$msg" ]; then
        echo "Messaggio vuoto, annullato."
        return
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
