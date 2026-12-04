#!/bin/bash

# Richiedi subito i permessi sudo per evitare che la richiesta password falsi i tempi
echo "Richiesta privilegi sudo per lo svuotamento della cache del kernel..."
sudo -v || { echo "Error: sudo privileges required to drop caches."; exit 1; }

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
    echo "Error: executable $PROG not found or not executable."
    exit 1
fi

# Automatically extract the active BLOCK_SIZE value from words.c
BS=$(grep -E '^[[:space:]]*#define[[:space:]]+BLOCK_SIZE' "$SRC" | awk '{print $3}' | tr -d '\r')
if [ -z "$BS" ]; then
    COL_WORDS="words"
else
    COL_WORDS="words(BS: $BS)"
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

# Funzione per svuotare la Page Cache di Linux
drop_caches() {
    sync
    echo 3 | sudo tee /proc/sys/vm/drop_caches > /dev/null
}

# Helper function to measure execution time in milliseconds (Cold Cache)
measure_ms() {
    local start end
    drop_caches
    start=$(date +%s%N)
    eval "$1" > /dev/null 2>&1
    end=$(date +%s%N)
    awk -v s="$start" -v e="$end" 'BEGIN { printf "%.2f", (e - s) / 1000000 }'
}

echo "Analyzing $NUM_FILES files ($COL_WORDS) [COLD CACHE MODE]..."

# 1. Sequential mode (1 process per file)
T_FIND_SEQ=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec wc -w {} \;")
T_WORDS_SEQ=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec \"$PROG\" {} \;")

# 2. Batch mode (grouped arguments)
T_FIND_BATCH=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec wc -w {} +")
T_WORDS_BATCH=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec \"$PROG\" {} +")

# 3. Parallel mode (all CPU cores via xargs)
T_FIND_PAR=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -print0 | xargs -0 -n 1 -P \"$(nproc)\" wc -w")
T_WORDS_PAR=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -print0 | xargs -0 -n 1 -P \"$(nproc)\" \"$PROG\"")

# Total words counted by find (+ wc -w)
TOT_WORDS_FIND=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -exec wc -w {} + | tail -n 1 | awk '{print $1}')

# Total words counted by ./words
TOT_WORDS_PROG=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -exec "$PROG" {} \; | grep "^words" | awk -F':' '{sum += $2} END {print sum}')

# Print summary table
echo ""
echo "======================================================================"
printf " WORD COUNT EXECUTION TIME COMPARISON - COLD CACHE (%d .txt files)\n" "$NUM_FILES"
echo "======================================================================"
printf "%-30s | %13s | %19s\n" "Mode" "find (wc -w)" "$COL_WORDS"
echo "-------------------------------+---------------+---------------------"
printf "%-30s | %10s ms | %16s ms\n" "Sequential (1 proc/file)" "$T_FIND_SEQ" "$T_WORDS_SEQ"
printf "%-30s | %10s ms | %16s ms\n" "Batch (-exec ... +)" "$T_FIND_BATCH" "$T_WORDS_BATCH"
printf "%-30s | %10s ms | %16s ms\n" "Parallel ($(nproc) cores)" "$T_FIND_PAR" "$T_WORDS_PAR"
echo "======================================================================"
echo ""
echo "WORD COUNT SUMMARY:"
printf " - Total words counted by find (wc -w) : %s\n" "$TOT_WORDS_FIND"
printf " - Total words counted by %-12s : %s\n" "$COL_WORDS" "$TOT_WORDS_PROG"
echo ""
