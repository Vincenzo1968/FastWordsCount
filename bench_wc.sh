#!/bin/bash

TARGET_DIR="/home/vincenzo/AAA_DATI_21042026"
PROG="./words"

if [ ! -x "$PROG" ]; then
    echo "Errore: eseguibile $PROG non trovato o non eseguibile."
    exit 1
fi

NUM_FILES=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" | wc -l)

# Funzione per misurare il tempo in millisecondi
measure_ms() {
    local start end
    start=$(date +%s%N)
    eval "$1" > /dev/null 2>&1
    end=$(date +%s%N)
    awk -v s="$start" -v e="$end" 'BEGIN { printf "%.2f", (e - s) / 1000000 }'
}

echo "Analisi dei $NUM_FILES file in corso..."

# 1. Tempi modalità Sequenziale (1 processo per ogni file)
T_FIND_SEQ=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec wc -w {} \;")
T_WORDS_SEQ=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec \"$PROG\" {} \;")

# 2. Tempi modalità Batch / Raggruppata (tutti i file in una singola chiamata, dove supportato)
T_FIND_BATCH=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -exec wc -w {} +")

# 3. Tempi modalità Parallela (tutti i core della CPU con xargs)
T_FIND_PAR=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -print0 | xargs -0 -n 1 -P \"$(nproc)\" wc -w")
T_WORDS_PAR=$(measure_ms "find \"$TARGET_DIR\" -maxdepth 1 -type f -name \"*.txt\" -print0 | xargs -0 -n 1 -P \"$(nproc)\" \"$PROG\"")

# Calcolo totale parole contate da find (+ wc -w)
TOT_WORDS_FIND=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -exec wc -w {} + | tail -n 1 | awk '{print $1}')

# Calcolo totale parole contate da ./words (somma la riga "words : N" di ogni file)
TOT_WORDS_PROG=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -exec "$PROG" {} \; | grep "^words" | awk -F':' '{sum += $2} END {print sum}')

# Stampa della tabella riepilogativa
echo ""
echo "=================================================================="
printf " CONFRONTO TEMPI DI CONTEGGIO PAROLE (%d file .txt)\n" "$NUM_FILES"
echo "=================================================================="
printf "%-32s | %13s | %13s\n" "Modalità" "find (wc -w)" "words"
echo "---------------------------------+---------------+---------------"
printf "%-32s | %10s ms | %10s ms\n" "Sequenziale (1 proc/file)" "$T_FIND_SEQ" "$T_WORDS_SEQ"
printf "%-32s | %10s ms | %13s\n" "Batch (-exec ... +)" "$T_FIND_BATCH" "N/D (1 file)"
printf "%-32s | %10s ms | %10s ms\n" "Parallelo ($(nproc) core)" "$T_FIND_PAR" "$T_WORDS_PAR"
echo "=================================================================="
echo ""
echo "RIEPILOGO CONTEGGIO PAROLE:"
printf " - Totale parole contate da find (wc -w) : %s\n" "$TOT_WORDS_FIND"
printf " - Totale parole contate da words        : %s\n" "$TOT_WORDS_PROG"
echo ""
