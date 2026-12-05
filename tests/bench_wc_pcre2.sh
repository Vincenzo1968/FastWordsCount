#!/bin/bash

# 1. Leggi la cartella da riga di comando ($1) oppure chiedila interattivamente
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(dirname "$SCRIPT_DIR")"
SRC="$ROOT_DIR/src/words.c"

find_exec() {
    local name="$1"
    if [ -x "$ROOT_DIR/src/$name" ]; then
        echo "$ROOT_DIR/src/$name"
    elif [ -x "/usr/local/bin/$name" ]; then
        echo "/usr/local/bin/$name"
    else
        echo ""
    fi
}

PROG=$(find_exec "words")
PROG_VLCREGEX=$(find_exec "words_vlcRegexLibrary")
PROG_PCRE2=$(find_exec "words_pcre2")
PROG_VLC_JIT=$(find_exec "words_vlc_JIT")
PROG_PCRE2_JIT=$(find_exec "words_pcre2_JIT")

for bin in words words_vlcRegexLibrary words_pcre2 words_vlc_JIT words_pcre2_JIT; do
    if [ -z "$(find_exec "$bin")" ]; then
        echo "Error: executable '$bin' not found in src/ or /usr/local/bin."
        exit 1
    fi
done

BS=$(grep -E '^[[:space:]]*#define[[:space:]]+BLOCK_SIZE' "$SRC" | awk '{print $3}' | tr -d '\r')
COL_WORDS="words(BS:$BS)"
COL_VLCREGEX="words_vlcRegexLibrary"
COL_PCRE2="words_pcre2"
COL_VLC_JIT="words_vlc_JIT"
COL_PCRE2_JIT="words_pcre2_JIT"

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

echo "Analyzing $NUM_FILES files in RAM ($COL_WORDS vs regex engines)..."

run_seq() { find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -exec "$@" {} \;; }
run_bat() { find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -exec "$@" {} +; }
run_par() { find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -print0 | xargs -0 -n 1 -P "$(nproc)" "$@"; }
sum_w()   { run_seq "$@" | grep -E "^(words|parole)" | awk -F':' '{sum += $2} END {print sum}'; }

# 1. Sequential mode (1 process per file)
T_FIND_SEQ=$(measure_ms "run_seq wc -w")
T_WORDS_SEQ=$(measure_ms "run_seq \"$PROG\"")
T_VLCREGEX_SEQ=$(measure_ms "run_seq \"$PROG_VLCREGEX\"")
T_PCRE2_SEQ=$(measure_ms "run_seq \"$PROG_PCRE2\"")
T_VLC_JIT_SEQ=$(measure_ms "run_seq \"$PROG_VLC_JIT\"")
T_PCRE2_JIT_SEQ=$(measure_ms "run_seq \"$PROG_PCRE2_JIT\"")

# 2. Batch mode
T_FIND_BATCH=$(measure_ms "run_bat wc -w")
T_WORDS_BATCH=$(measure_ms "run_bat \"$PROG\"")
T_VLCREGEX_BATCH=$(measure_ms "run_bat \"$PROG_VLCREGEX\"")
T_PCRE2_BATCH=$(measure_ms "run_bat \"$PROG_PCRE2\"")
T_VLC_JIT_BATCH=$(measure_ms "run_bat \"$PROG_VLC_JIT\"")
T_PCRE2_JIT_BATCH=$(measure_ms "run_bat \"$PROG_PCRE2_JIT\"")

# 3. Parallel mode (all CPU cores)
T_FIND_PAR=$(measure_ms "run_par wc -w")
T_WORDS_PAR=$(measure_ms "run_par \"$PROG\"")
T_VLCREGEX_PAR=$(measure_ms "run_par \"$PROG_VLCREGEX\"")
T_PCRE2_PAR=$(measure_ms "run_par \"$PROG_PCRE2\"")
T_VLC_JIT_PAR=$(measure_ms "run_par \"$PROG_VLC_JIT\"")
T_PCRE2_JIT_PAR=$(measure_ms "run_par \"$PROG_PCRE2_JIT\"")

# Word count totals
TOT_FIND=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -exec wc -w {} + | tail -n 1 | awk '{print $1}')
TOT_WORDS=$(sum_w "$PROG")
TOT_VLCREGEX=$(sum_w "$PROG_VLCREGEX")
TOT_PCRE2=$(sum_w "$PROG_PCRE2")
TOT_VLC_JIT=$(sum_w "$PROG_VLC_JIT")
TOT_PCRE2_JIT=$(sum_w "$PROG_PCRE2_JIT")

SEP_EQ=$(printf '=%.0s' {1..140})
SEP_LN="---------------------------+---------------+-------------------+-----------------------+-----------------+-----------------+-----------------"
FMT_H="%-26s | %13s | %17s | %21s | %15s | %15s | %15s\n"
FMT_R="%-26s | %10s ms | %14s ms | %18s ms | %12s ms | %12s ms | %12s ms\n"

echo ""
echo "$SEP_EQ"
printf " WORD COUNT EXECUTION TIME COMPARISON - RAM DISK (%d .txt files)\n" "$NUM_FILES"
echo "$SEP_EQ"
printf "$FMT_H" "Mode" "find (wc -w)" "$COL_WORDS" "$COL_VLCREGEX" "$COL_PCRE2" "$COL_VLC_JIT" "$COL_PCRE2_JIT"
echo "$SEP_LN"
printf "$FMT_R" "Sequential (1 proc/file)" "$T_FIND_SEQ" "$T_WORDS_SEQ" "$T_VLCREGEX_SEQ" "$T_PCRE2_SEQ" "$T_VLC_JIT_SEQ" "$T_PCRE2_JIT_SEQ"
printf "$FMT_R" "Batch (-exec ... +)" "$T_FIND_BATCH" "$T_WORDS_BATCH" "$T_VLCREGEX_BATCH" "$T_PCRE2_BATCH" "$T_VLC_JIT_BATCH" "$T_PCRE2_JIT_BATCH"
printf "$FMT_R" "Parallel ($(nproc) cores)" "$T_FIND_PAR" "$T_WORDS_PAR" "$T_VLCREGEX_PAR" "$T_PCRE2_PAR" "$T_VLC_JIT_PAR" "$T_PCRE2_JIT_PAR"
echo "$SEP_EQ"
echo ""
echo "WORD COUNT SUMMARY:"
printf " - Total words counted by %-21s : %s\n" "find (wc -w)" "$TOT_FIND"
printf " - Total words counted by %-21s : %s\n" "$COL_WORDS" "$TOT_WORDS"
printf " - Total words counted by %-21s : %s\n" "$COL_VLCREGEX" "$TOT_VLCREGEX"
printf " - Total words counted by %-21s : %s\n" "$COL_PCRE2" "$TOT_PCRE2"
printf " - Total words counted by %-21s : %s\n" "$COL_VLC_JIT" "$TOT_VLC_JIT"
printf " - Total words counted by %-21s : %s\n" "$COL_PCRE2_JIT" "$TOT_PCRE2_JIT"
echo ""
