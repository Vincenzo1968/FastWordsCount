# FastWordsCount

**FastWordsCount** is a high-performance command-line utility written in C for counting bytes, lines, longest line length, words, and longest word length in text files.

Alongside the main optimized buffered reader (`words`), the project includes two regex-based comparison implementations built on **PCRE2** (`words_pcre2`) and **[vlcRegexLibrary](https://github.com)** (`words_vlcRegexLibrary`), plus a benchmark suite comparing all of them against GNU `wc -w`.

---

## Features

* **High-Speed Buffered I/O (`words`)**: Processes files in configurable blocks (default: `32768` bytes) with a fast-path for single-file execution and multi-file batch support.
* **Regex Engine Comparisons**:
  * `words_pcre2`: Uses `mmap` and **PCRE2** (with JIT compilation when available).
  * `words_vlcRegexLibrary`: Uses `mmap` and **[libvlcregex](https://github.com)** to parse the regex into an Abstract Syntax Tree (AST) and evaluate matches directly on the AST nodes.
* **Hardware & Build Diagnostics (`-w`, `--hardware-info`)**: Displays compiler version, optimization level, C standard, OS/kernel info, CPU model, allowed logical CPUs (via `sched_getaffinity`), RAM statistics, and process peak RSS.
* **Bilingual Output (`-i`, `--italian-msg`)**: Supports both English (default) and Italian output for reports and hardware diagnostics.

> **Note on Character Encoding:** All implementations are byte-oriented and classify word characters using Latin-1 byte ranges (`[A-Za-z\xC0-\xD6\xD9-\xF6\xF9-\xFF]+`). Multibyte UTF-8 accented letters may therefore be split across bytes.

---

## Directory Structure

* `src/` — C source and header files:
  * `words.c`: Main buffered word counter using `vlcOptionParser`.
  * `words_pcre2.c`: Memory-mapped word counter using `libpcre2-8`.
  * `words_vlcRegexLibrary.c`: Memory-mapped word counter using `libvlcregex`.
  * `my_utils.c` / `my_utils.h`: Cross-platform hardware and build information helper (`PrintHardwareInfo`).
* `tests/` — Benchmark and memory-check scripts (`bench_wc_pcre2.sh`, `test_valgrind.sh`).

---

## Dependencies

* **Required**:
  * C compiler (`gcc` or `clang`) and GNU Autotools (`autoconf`, `automake`)
  * [vlcOptionParser](https://github.com) (`-lvlcOptionParser`)
* **Optional** (automatically detected by `./configure`):
  * **PCRE2** (`libpcre2-8-dev` / `-lpcre2-8`) — enables building `words_pcre2`
  * **[vlcRegexLibrary](https://github.com)** (`-lvlcregex`) — enables building `words_vlcRegexLibrary`

---

## Building and Installing

From the root directory of the repository:

```bash
autoreconf -fi
./configure
make -j\$(nproc)
sudo make install
```

To clean generated build artifacts before committing:

```bash
make distclean
```

---

## Usage

### `words` (Main CLI)

```bash
words [OPTIONS] FILES...
```

**Options:**
* `-h, --help` — Print usage message and exit
* `-v, --version` — Print version and GPLv3 license information
* `-b, --block-size <int>` — Set read buffer size in bytes (default: `32768`)
* `-w, --hardware-info` — Print PC hardware and build configuration details
* `-i, --italian-msg` — Display report and hardware messages in Italian

**Examples:**
```bash
# Fast single-file count (English output)
words document.txt

# Count multiple files with custom buffer size, hardware info, and Italian output
words -b 65536 -w -i file1.txt file2.txt
```

### `words_pcre2` and `words_vlcRegexLibrary`

```bash
words_pcre2 InputFileName [w] [i]
words_vlcRegexLibrary InputFileName [w] [i]
```

* `w` — Print PC hardware and software information
* `i` — Show messages in Italian

**Example:**
```bash
words_vlcRegexLibrary document.txt wi
```

---

## Benchmark Results

Tested on **79 `.txt` files** (258,725 total words) on an Intel Core i5-3350P (4 cores, Linux x86_64) using `tests/bench_wc_pcre2.sh`:

| Execution Mode | `find (wc -w)` | `words(BS:32768)` | `words_vlcRegexLibrary` | `words_pcre2` |
| :--- | :---: | :---: | :---: | :---: |
| **Sequential** (`1 proc/file`) | 96.96 ms | **86.10 ms** | 174.93 ms | 112.43 ms |
| **Batch** (`-exec ... +`) | 18.57 ms | **14.81 ms** | N/A (1 file) | N/A (1 file) |
| **Parallel** (`4 cores`) | 37.27 ms | **32.82 ms** | 43.14 ms | 34.33 ms |

> *Note: `wc -w` counts whitespace-delimited tokens (232,932), whereas `words`, `words_vlcRegexLibrary`, and `words_pcre2` count alphabetic words matching `[A-Za-z\xC0-\xD6\xD9-\xF6\xF9-\xFF]+` (258,725).*

---

## License

This project is licensed under the **GNU General Public License v3.0 (GPLv3)** — see the `COPYING` file for details.

