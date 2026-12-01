#!/bin/bash

TARGET_DIR="/home/vincenzo/AAA_DATI_21042026"
PROG="./src/words"
SRC="src/words.c"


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

NUM_FILES=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" | wc -l)

# Helper function to measure execution time in milliseconds
measure_ms() {
    local start end
    start=$(date +%s%N)
    eval "$1" > /dev/null 2>&1
    end=$(date +%s%N)
    awk -v s="$start" -v e="$end" 'BEGIN { printf "%.2f", (e - s) / 1000000 }'
}

echo "Analyzing $NUM_FILES files ($COL_WORDS)..."

# 1. Sequential mode (1 process per file)
T_FIND_SEQ=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec wc -w {} \;")
T_WORDS_SEQ=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec \"$PROG\" {} \;")

# 2. Batch mode (grouped arguments)
T_FIND_BATCH=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec wc -w {} +")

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
printf " WORD COUNT EXECUTION TIME COMPARISON (%d .txt files)\n" "$NUM_FILES"
echo "======================================================================"
printf "%-30s | %13s | %19s\n" "Mode" "find (wc -w)" "$COL_WORDS"
echo "-------------------------------+---------------+---------------------"
printf "%-30s | %10s ms | %16s ms\n" "Sequential (1 proc/file)" "$T_FIND_SEQ" "$T_WORDS_SEQ"
printf "%-30s | %10s ms | %19s\n" "Batch (-exec ... +)" "$T_FIND_BATCH" "N/A (1 file)"
printf "%-30s | %10s ms | %16s ms\n" "Parallel ($(nproc) cores)" "$T_FIND_PAR" "$T_WORDS_PAR"
echo "======================================================================"
echo ""
echo "WORD COUNT SUMMARY:"
printf " - Total words counted by find (wc -w) : %s\n" "$TOT_WORDS_FIND"
printf " - Total words counted by %-12s : %s\n" "$COL_WORDS" "$TOT_WORDS_PROG"
echo ""
