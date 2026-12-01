#!/bin/bash

# 1. Leggi la cartella da riga di comando ($1) oppure chiedila interattivamente
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(dirname "$SCRIPT_DIR")"
SRC="$ROOT_DIR/src/words.c"

if [ -x "$ROOT_DIR/src/words" ]; then
    PROG="$ROOT_DIR/src/words"
elif [ -x "/usr/local/bin/words" ]; then
    PROG="/usr/local/bin/words"
else
    echo "Error: executable 'words' not found in src/ or /usr/local/bin."
    exit 1
fi


if [ ! -x "$PROG" ]; then
    echo "Errore: eseguibile $PROG non trovato o non eseguibile."
    exit 1
fi

# Read target directory from CLI argument ($1) or ask interactively
if [ -n "$1" ]; then
    TARGET_DIR="$1"
else
    read -e -p "Enter the directory path containing .txt files to scan: " TARGET_DIR
fi

TARGET_DIR="${TARGET_DIR/#\~/$HOME}"
TARGET_DIR="${TARGET_DIR%/}"

if [ -z "$TARGET_DIR" ] || [ ! -d "$TARGET_DIR" ]; then
    echo "Error: directory '$TARGET_DIR' does not exist or is not accessible."
    exit 1
fi

NUM_FILES=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" | wc -l)
TOTAL_BYTES=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -exec stat -c%s {} + | awk '{s+=$1} END {print s}')
TOTAL_MB=$(awk -v b="$TOTAL_BYTES" 'BEGIN {printf "%.2f", b/1048576}')

# Funzione helper per misurare il tempo in millisecondi
measure_ms() {
    local start end
    start=$(date +%s%N)
    eval "$1" > /dev/null 2>&1
    end=$(date +%s%N)
    awk -v s="$start" -v e="$end" 'BEGIN { printf "%.2f", (e - s) / 1000000 }'
}

echo "Esecuzione benchmark su $NUM_FILES file ($TOTAL_MB MB totali)..."

# Misurazioni
T_SOLO_FIND=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\"")
T_BASH_WORDS=$(measure_ms "for f in \"$TARGET_DIR\"/*.txt; do \"$PROG\" \"\$f\"; done")
T_FIND_WORDS=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec \"$PROG\" {} \;")
T_XARGS_WORDS=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -print0 | xargs -0 -n 1 -P \"$(nproc)\" \"$PROG\"")
T_FIND_WC=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec wc -w {} +")

echo ""
echo "==============================================================================================="
printf " CONFRONTO TEMPI DI ESECUZIONE (%d file .txt | %s MB)\n" "$NUM_FILES" "$TOTAL_MB"
echo "==============================================================================================="
printf "%-28s | %14s | %14s | %14s | %14s\n" \
    "Modalità" "Solo 'find'" "Bash + ./words" "find + ./words" "find + wc -w"
echo "-----------------------------+----------------+----------------+----------------+----------------"
printf "%-28s | %11s ms | %11s ms | %11s ms | %11s ms\n" \
    "Sequenziale (1 proc/file)" "$T_SOLO_FIND" "$T_BASH_WORDS" "$T_FIND_WORDS" "$T_FIND_WC"
printf "%-28s | %14s | %14s | %11s ms | %14s\n" \
    "Parallelo (xargs $(nproc) core)" "-" "-" "$T_XARGS_WORDS" "-"
echo "==============================================================================================="
echo "Nota: 'Solo find' misura unicamente il tempo di ricerca dei file su disco senza leggerli."
