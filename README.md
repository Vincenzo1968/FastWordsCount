# FastWordsCount

**FastWordsCount** is a high-performance command-line utility written in C for counting bytes, lines, longest line length, words, and longest word length in text files.

Alongside the main optimized buffered reader (`words`), the project includes two regex-based comparison implementations built on **PCRE2** (`words_pcre2`) and **[vlcRegexLibrary](https://github.com)** (`words_vlcRegexLibrary`), plus a benchmark suite comparing all of them against GNU `wc -w`.

---

## Features

* **High-Speed Buffered I/O (`words`)**: Processes files in configurable blocks (default: `32768` bytes) with a fast-path for single-file execution and multi-file batch support.
* **Regex Engine Comparisons**:
  * `words_pcre2`: Uses `mmap` and **PCRE2** (with JIT compilation when available).
    - `words_vlcRegexLibrary`: Uses `mmap` and **libvlcregex** to parse the regex into an AST, compile it to bytecode, and execute matches on its stack-based VM with bitmap fast-skip.
* **Hardware & Build Diagnostics (`-w`, `--hardware-info`)**: Displays compiler version, optimization level, C standard, OS/kernel info, CPU model, allowed logical CPUs (via `sched_getaffinity`), RAM statistics, and process peak RSS.
* **Bilingual Output (`-i`, `--italian-msg`)**: Supports both English (default) and Italian output for reports and hardware diagnostics.

> **Note on Character Encoding:** `words_vlcRegexLibrary` and `words_pcre2` (compiled with `PCRE2_UTF`) read the input as UTF-8 and use the pattern `[A-Za-z\xC0-\xD6\xD9-\xF6\xF9-\xFF]+` on Unicode code points, so accented letters count as single characters. `words` is byte-oriented and applies the same ranges to Latin-1 bytes: on UTF-8 files with accented letters its word count can therefore differ from the other two.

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
| **Sequential** (`1 proc/file`) | 79.66 ms | **67.46 ms** | 80.92 ms | 88.17 ms |
| **Batch** (`-exec ... +`) | 14.73 ms | **11.03 ms** | N/A (1 file) | N/A (1 file) |
| **Parallel** (`4 cores`) | 37.83 ms | **33.56 ms** | 36.97 ms | 43.42 ms |

> *Note: `wc -w` counts whitespace-delimited tokens (232,932), whereas `words`, `words_vlcRegexLibrary`, and `words_pcre2` count alphabetic words matching `[A-Za-z\xC0-\xD6\xD9-\xF6\xF9-\xFF]+` (258,725).*

---

## License

This project is licensed under the **GNU General Public License v3.0 (GPLv3)** — see the `COPYING` file for details.

