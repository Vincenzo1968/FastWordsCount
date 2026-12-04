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

if [ -x "$ROOT_DIR/src/words_vlcRegexLibrary" ]; then
    PROG_VLCREGEX="$ROOT_DIR/src/words_vlcRegexLibrary"
elif [ -x "/usr/local/bin/words_vlcRegexLibrary" ]; then
    PROG_VLCREGEX="/usr/local/bin/words_vlcRegexLibrary"
else
    echo "Error: executable 'words_vlcRegexLibrary' not found in src/ or /usr/local/bin."
    exit 1
fi

if [ -x "$ROOT_DIR/src/words_pcre2" ]; then
    PROG_PCRE2="$ROOT_DIR/src/words_pcre2"
elif [ -x "/usr/local/bin/words_pcre2" ]; then
    PROG_PCRE2="/usr/local/bin/words_pcre2"
else
    echo "Error: executable 'words_pcre2' not found in src/ or /usr/local/bin."
    exit 1
fi

BS=$(grep -E '^[[:space:]]*#define[[:space:]]+BLOCK_SIZE' "$SRC" | awk '{print $3}' | tr -d '\r')
COL_WORDS="words(BS:$BS)"
COL_VLCREGEX="words_vlcRegexLibrary"

# Read target directory from CLI argument ($1) or ask interactively
if [ -n "$1" ]; then
    ORIG_DIR="$1"
else
    read -e -p "Enter the directory path containing .txt files to scan: " ORIG_DIR
fi

ORIG_DIR="${ORIG_DIR/#\~/$HOME}"
ORIG_DIR="${ORIG_DIR%/}"

if [ -z "$ORIG_DIR" ] || [ ! -d "$ORIG_DIR" ]; then
    echo "Error: directory '$ORIG_DIR' does not exist or is not accessible."
    exit 1
fi

# Crea una directory temporanea in RAM (/dev/shm) e assicurati che venga rimossa all'uscita
RAM_DIR=$(mktemp -d /dev/shm/fastwordscount_bench.XXXXXX)
cleanup() {
    rm -rf "$RAM_DIR"
}
trap cleanup EXIT INT TERM

echo "Copying .txt files to RAM disk ($RAM_DIR)..."
find "$ORIG_DIR" -maxdepth 1 -type f -name "*.txt" -exec cp {} "$RAM_DIR/" \;

TARGET_DIR="$RAM_DIR"
NUM_FILES=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" | wc -l)

if [ "$NUM_FILES" -eq 0 ]; then
    echo "Error: no .txt files found in '$ORIG_DIR'."
    exit 1
fi

measure_ms() {
    local start end
    start=$(date +%s%N)
    eval "$1" > /dev/null 2>&1
    end=$(date +%s%N)
    awk -v s="$start" -v e="$end" 'BEGIN { printf "%.2f", (e - s) / 1000000 }'
}

# Warm-up rapido per portare la CPU a regime (Turbo Boost) e caricare le shared library
find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -exec "$PROG" {} + > /dev/null 2>&1

echo "Analyzing $NUM_FILES files in RAM ($COL_WORDS vs $COL_VLCREGEX vs words_pcre2)..."

# 1. Sequential mode (1 process per file)
T_FIND_SEQ=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec wc -w {} \;")
T_WORDS_SEQ=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec \"$PROG\" {} \;")
T_VLCREGEX_SEQ=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec \"$PROG_VLCREGEX\" {} \;")
T_PCRE2_SEQ=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec \"$PROG_PCRE2\" {} \;")

# 2. Batch mode
T_FIND_BATCH=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec wc -w {} +")
T_WORDS_BATCH=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec \"$PROG\" {} +")
T_VLCREGEX_BATCH=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec \"$PROG_VLCREGEX\" {} +")
T_PCRE2_BATCH=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec \"$PROG_PCRE2\" {} +")

# 3. Parallel mode (all CPU cores)
T_FIND_PAR=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -print0 | xargs -0 -n 1 -P \"$(nproc)\" wc -w")
T_WORDS_PAR=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -print0 | xargs -0 -n 1 -P \"$(nproc)\" \"$PROG\"")
T_VLCREGEX_PAR=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -print0 | xargs -0 -n 1 -P \"$(nproc)\" \"$PROG_VLCREGEX\"")
T_PCRE2_PAR=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -print0 | xargs -0 -n 1 -P \"$(nproc)\" \"$PROG_PCRE2\"")

# Word count totals
TOT_FIND=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -exec wc -w {} + | tail -n 1 | awk '{print $1}')
TOT_WORDS=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -exec "$PROG" {} \; | grep -E "^(words|parole)" | awk -F':' '{sum += $2} END {print sum}')
TOT_VLCREGEX=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -exec "$PROG_VLCREGEX" {} \; | grep -E "^(words|parole)" | awk -F':' '{sum += $2} END {print sum}')
TOT_PCRE2=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -exec "$PROG_PCRE2" {} \; | grep -E "^(words|parole)" | awk -F':' '{sum += $2} END {print sum}')

echo ""
echo "============================================================================================================"
printf " WORD COUNT EXECUTION TIME COMPARISON - RAM DISK (%d .txt files)\n" "$NUM_FILES"
echo "============================================================================================================"
printf "%-26s | %13s | %17s | %21s | %15s\n" "Mode" "find (wc -w)" "$COL_WORDS" "$COL_VLCREGEX" "words_pcre2"
echo "---------------------------+---------------+-------------------+-----------------------+-----------------"
printf "%-26s | %10s ms | %14s ms | %18s ms | %12s ms\n" "Sequential (1 proc/file)" "$T_FIND_SEQ" "$T_WORDS_SEQ" "$T_VLCREGEX_SEQ" "$T_PCRE2_SEQ"
printf "%-26s | %10s ms | %14s ms | %18s ms | %12s ms\n" "Batch (-exec ... +)" "$T_FIND_BATCH" "$T_WORDS_BATCH" "$T_VLCREGEX_BATCH" "$T_PCRE2_BATCH"
printf "%-26s | %10s ms | %14s ms | %18s ms | %12s ms\n" "Parallel ($(nproc) cores)" "$T_FIND_PAR" "$T_WORDS_PAR" "$T_VLCREGEX_PAR" "$T_PCRE2_PAR"
echo "============================================================================================================"
echo ""
echo "WORD COUNT SUMMARY:"
printf " - Total words counted by %-21s : %s\n" "find (wc -w)" "$TOT_FIND"
printf " - Total words counted by %-21s : %s\n" "$COL_WORDS" "$TOT_WORDS"
printf " - Total words counted by %-21s : %s\n" "$COL_VLCREGEX" "$TOT_VLCREGEX"
printf " - Total words counted by %-21s : %s\n" "words_pcre2" "$TOT_PCRE2"
echo ""
