# FastWordsCount

A fast, lightweight command-line utility written in C for counting characters, lines, and words in text files, as well as finding the longest line and the longest word.

## Features

* **High Performance**: Reads files using an 8 KB buffer and optimizes character classification without heavy library overhead.
* **Detailed Statistics**: Reports total characters, total rows, longest row length, total words, and the longest word found.
* **Benchmark Suite**: Includes Bash scripts (`bench_wc.sh` and `benchmark.sh`) to compare execution times against standard system utilities (`find` and `wc -w`).

## How to compile

### Linux

```bash
gcc -Wall -W -std=c99 -O3 -funroll-loops words.c -o words
```

For a statically linked binary:

```bash
gcc -Wall -W -std=c99 -O3 -funroll-loops -static words.c -o words
```

### Windows

```bash
gcc -Wall -W -std=c99 -O3 -funroll-loops -static words.c -o words.exe
```

## Benchmarking

Make the benchmark scripts executable and run them against a directory of `.txt` files (update `TARGET_DIR` inside the scripts if needed):

```bash
chmod +x bench_wc.sh benchmark.sh
./bench_wc.sh
```

## How to use

### Linux

```bash
./words myfile.txt
```

### Windows

```cmd
words myfile.txt
```

### Example output

```text
\$ ./words /home/vincenzo/AAA_DATI_21042026/MyGit/AAA_TXT/regexprtrans_01.txt
Time taken -> 0.00012 seconds


characters   : 8766
rows         : 610
longest row  : 62
words        : 1073

longest word is long 14 characters

one of the longest words: "sottolineatura".
```

## Valgrind test

```bash
$ ./test_valgrind.sh 
==================================================================
 SUITE DI TEST CON VALGRIND PER ./words
==================================================================
[TEST 1] Nessun argomento (stampa help)                ... OK (Exit code: 255)
[TEST 2] File inesistente                              ... OK (Exit code: 0)
[TEST 3] File vuoto (0 byte)                           ... OK (Exit code: 0)
[TEST 4] File reale piccolo (regexprtrans_01.txt)      ... OK (Exit code: 0)
[TEST 5] File reale grande (mio.txt)                   ... OK (Exit code: 0)
==================================================================
 RISULTATO: TUTTI I 5 TEST SUPERATI SENZA ERRORI O LEAK!
==================================================================
```

## PCRE2 Baseline Benchmark

The repository also includes `words_pcre2.c` and `bench_wc_pcre2.sh` as a reference baseline using the **PCRE2** library (with JIT compilation enabled) and `mmap()`.

### How to compile `words_pcre2`

```bash
gcc -Wall -W -std=c99 -O3 words_pcre2.c -o words_pcre2 -lpcre2-8
```

### Benchmark output

```text
\$ ./bench_wc_pcre2.sh 
Analyzing 79 files (words(BS:32768) vs words_pcre2)...

====================================================================================
 WORD COUNT EXECUTION TIME COMPARISON (79 .txt files)
====================================================================================
Mode                       |  find (wc -w) |   words(BS:32768) |     words_pcre2
---------------------------+---------------+-------------------+-----------------
Sequential (1 proc/file)   |      84,14 ms |          71,75 ms |       102,89 ms
Batch (-exec ... +)        |      15,62 ms |      N/A (1 file) |    N/A (1 file)
Parallel (4 cores)         |      37,58 ms |          30,78 ms |        31,99 ms
====================================================================================

WORD COUNT SUMMARY:
 - Total words counted by find (wc -w) : 232929
 - Total words counted by words(BS:32768) : 254500
 - Total words counted by words_pcre2  : 258722
```

## License

This project is licensed under the GNU General Public License v3.0 - see the [COPYING](COPYING) file for details.
