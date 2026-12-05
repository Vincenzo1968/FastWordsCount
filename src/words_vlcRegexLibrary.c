/*
   Copyright (C) 2013-2026 Vincenzo Lo Cicero

   Author: Vincenzo Lo Cicero.
   e-mail: vincenzolocicero68@gmail.com

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://gnu.org>.
*/

#define _POSIX_C_SOURCE 200809L

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <vlc_regex_parser.h>
#include <vlc_regex_compile.h>
#include <vlc_regex_vm.h>

#include "my_utils.h"

#define MSG_REP_TIME_IT      "Tempo impiegato -> %5.5f secondi\n\n\n"
#define MSG_REP_TIME_EN      "Time taken -> %5.5f seconds\n\n\n"

#define MSG_REP_BYTES_IT     "byte             : %llu\n"
#define MSG_REP_BYTES_EN     "bytes            : %llu\n"

#define MSG_REP_ROWS_IT      "righe            : %llu\n"
#define MSG_REP_ROWS_EN      "rows             : %llu\n"

#define MSG_REP_MAXROW_IT    "riga più lunga   : %llu\n"
#define MSG_REP_MAXROW_EN    "longest row      : %llu\n"

#define MSG_REP_WORDS_IT     "parole           : %llu\n\n"
#define MSG_REP_WORDS_EN     "words            : %llu\n\n"

#define MSG_REP_MAXWLEN_IT   "la parola più lunga è composta da %llu caratteri\n\n"
#define MSG_REP_MAXWLEN_EN   "longest word is long %llu characters\n\n"

#define MSG_REP_LONGEST_IT   "una delle parole più lunghe: \"%s\".\n\n"
#define MSG_REP_LONGEST_EN   "one of the longest words: \"%s\".\n\n"

typedef struct
{
    uint64_t countBytes, countRows, maxRowLen, countWords, maxWordLen;
    char longestWord[1024];
} FindRec;

#ifdef USE_JIT
int doCountVlcRegex(const vlcregex_t *re, const char *filename, FindRec *rec)
#else
int doCountVlcRegex(const vlc_bytecode_prog_t *prog, const char *filename, FindRec *rec)
#endif
{
    memset(rec, 0, sizeof(FindRec));

    int fd = open(filename, O_RDONLY);
    if (fd < 0)
    {
        fprintf(stderr, "Error opening file %s.\n", filename);
        return -1;
    }

    struct stat st;
    if (fstat(fd, &st) < 0)
    {
        perror("fstat");
        close(fd);
        return -1;
    }

    if (st.st_size <= 0)
    {
        close(fd);
        return 0;
    }

    rec->countBytes = (uint64_t)st.st_size;

    const uint8_t *data = mmap(NULL, rec->countBytes, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (data == MAP_FAILED)
    {
        perror("mmap");
        rec->countBytes = 0;
        return -1;
    }

    /* Single-pass word + newline counting via memchr on inter-word gaps */
    uint64_t col = 0;
    size_t ovector[2] = { (size_t)-1, (size_t)-1 };
    size_t offset = 0;
    while (offset < (size_t)rec->countBytes)
    {
#ifdef USE_JIT
        int rc = vlcregex_exec(re, (const char *)data, (size_t)rec->countBytes, offset, ovector, 2);
#else
        int rc = vlc_vm_exec(prog, data, (size_t)rec->countBytes, offset, ovector, 2);
#endif
        size_t gap_end = (rc == VLC_MATCH_OK) ? ovector[0] : (size_t)rec->countBytes;
        size_t p = offset;
        while (p < gap_end)
        {
            const uint8_t *nl = memchr(data + p, '\n', gap_end - p);
            if (!nl) { col += (uint64_t)(gap_end - p); break; }
            size_t nl_pos = (size_t)(nl - data);
            col += (uint64_t)(nl_pos - p);
            rec->countRows++;
            if (col > rec->maxRowLen) rec->maxRowLen = col;
            col = 0;
            p = nl_pos + 1;
        }
        if (rc != VLC_MATCH_OK)
            break;

        uint64_t wlen = (uint64_t)(ovector[1] - ovector[0]);
        col += wlen;
        rec->countWords++;
        if (wlen > rec->maxWordLen)
        {
            rec->maxWordLen = wlen;
            size_t copy = wlen < 1023 ? (size_t)wlen : 1023;
            memcpy(rec->longestWord, data + ovector[0], copy);
            rec->longestWord[copy] = '\0';
        }
        offset = (size_t)ovector[1];
    }
    if (col > 0)
    {
        rec->countRows++;
        if (col > rec->maxRowLen) rec->maxRowLen = col;
    }

    munmap((void *)data, rec->countBytes);
    return 0;
}

int main(int argc, char *argv[])
{
    int bShowHwInfo = 0;
    int bShowItalianMsg = 0;

    if (argc < 2)
    {
        fprintf(stderr, "Usage: %s InputFileName [w] [i]\n"
                        "  w : print PC hardware and software information\n"
                        "  i : show messages in Italian\n", argv[0]);
        return 1;
    }

    for (int i = 2; i < argc; i++)
    {
        for (size_t j = 0; argv[i][j] != '\0'; j++)
        {
            if (argv[i][j] == 'w')
                bShowHwInfo = 1;
            else if (argv[i][j] == 'i')
                bShowItalianMsg = 1;
        }
    }

    const char *pat = "[A-Za-z\\xC0-\\xD6\\xD9-\\xF6\\xF9-\\xFF]+";
    RegexError err;

#ifdef USE_JIT
    vlcregex_t *re = vlcregex_compile(pat, strlen(pat), &err);
    if (!re) { fprintf(stderr, "Compile error: %s\n", err.message); return 1; }
#else
    RegexAstResult ast;
    if (!vlcregex_parse(pat, strlen(pat), &ast, &err))
    {
        fprintf(stderr, "Parse error: %s\n", err.message);
        return 1;
    }
    vlc_bytecode_prog_t *prog = vlc_regex_compile_ast(&ast.arena, ast.root, (uint32_t)ast.groupCount);
    if (!prog || prog->compile_error)
    {
        fprintf(stderr, "Bytecode compile error\n");
        vlcregex_ast_free(&ast);
        return 1;
    }
#endif

    int exitCode = 0, files = 0;
    for (int i = 1; i < argc; i++) {
        if (i >= 2 && (strcmp(argv[i], "w") == 0 || strcmp(argv[i], "i") == 0 || strcmp(argv[i], "wi") == 0 || strcmp(argv[i], "iw") == 0) && access(argv[i], F_OK) != 0)
            continue;
        files++;
        FindRec rec;
        clock_t c_start = clock();
#ifdef USE_JIT
        int ret = doCountVlcRegex(re, argv[i], &rec);
#else
        int ret = doCountVlcRegex(prog, argv[i], &rec);
#endif
        clock_t c_end = clock();
        if (ret != 0) { exitCode = 1; continue; }
        double time_taken = (double)(c_end - c_start) / CLOCKS_PER_SEC;
        printf(bShowItalianMsg ? MSG_REP_TIME_IT    : MSG_REP_TIME_EN,    time_taken);
        printf(bShowItalianMsg ? MSG_REP_BYTES_IT   : MSG_REP_BYTES_EN,   (unsigned long long)rec.countBytes);
        printf(bShowItalianMsg ? MSG_REP_ROWS_IT    : MSG_REP_ROWS_EN,    (unsigned long long)rec.countRows);
        printf(bShowItalianMsg ? MSG_REP_MAXROW_IT  : MSG_REP_MAXROW_EN,  (unsigned long long)rec.maxRowLen);
        printf(bShowItalianMsg ? MSG_REP_WORDS_IT   : MSG_REP_WORDS_EN,   (unsigned long long)rec.countWords);
        printf(bShowItalianMsg ? MSG_REP_MAXWLEN_IT : MSG_REP_MAXWLEN_EN, (unsigned long long)rec.maxWordLen);
        printf(bShowItalianMsg ? MSG_REP_LONGEST_IT : MSG_REP_LONGEST_EN, rec.longestWord);
    }

#ifdef USE_JIT
    vlcregex_free(re);
#else
    vlcregex_ast_free(&ast);
#endif

    if (files == 0) exitCode = 1;

    if (bShowHwInfo)
        PrintHardwareInfo(bShowItalianMsg);

    return exitCode;
}
