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

/* Valuta ricorsivamente i nodi di una classe di caratteri [...] sull'AST */
static int ast_match_set_node(const nodeType *node, uint32_t byteVal)
{
    if (!node)
        return 0;

    if (node->type == typeOpr)
    {
        if (node->type1 == AST_SET_ITEMS)
        {
            for (int i = 0; i < node->u.opr.nops; i++)
            {
                if (ast_match_set_node(node->u.opr.op[i], byteVal))
                    return 1;
            }
            return 0;
        }
        else if (node->type1 == AST_RANGE && node->u.opr.nops == 2)
        {
            const nodeType *lo = node->u.opr.op[0];
            const nodeType *hi = node->u.opr.op[1];
            if (lo && hi && lo->hasCodepoint && hi->hasCodepoint)
                return (byteVal >= lo->codepoint && byteVal <= hi->codepoint);
            return 0;
        }
    }
    else if (node->type == typeCon && node->hasCodepoint)
    {
        return (byteVal == node->codepoint);
    }

    return 0;
}

/* Valuta un nodo AST a partire da offset; restituisce la lunghezza del match o -1 */
static int64_t ast_match_at(const nodeType *node, const uint8_t *data, uint64_t len, uint64_t offset)
{
    if (!node || offset >= len)
        return -1;

    switch (node->type1)
    {
        case AST_PLUS:
        {
            const nodeType *child = node->u.opr.op[0];
            uint64_t cur = offset;
            while (cur < len)
            {
                int64_t step = ast_match_at(child, data, len, cur);
                if (step <= 0)
                    break;
                cur += (uint64_t)step;
            }
            return (cur > offset) ? (int64_t)(cur - offset) : -1;
        }

        case AST_POSITIVE_SET:
            return ast_match_set_node(node->u.opr.op[0], data[offset]) ? 1 : -1;

        case AST_NEGATIVE_SET:
            return !ast_match_set_node(node->u.opr.op[0], data[offset]) ? 1 : -1;

        default:
            if (node->type == typeCon && node->hasCodepoint)
                return (data[offset] == node->codepoint) ? 1 : -1;
            return -1;
    }
}

int doCountVlcRegex(const char *filename, FindRec *rec)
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

    /* Row counting */
    uint64_t col = 0;
    for (uint64_t i = 0; i < rec->countBytes; i++)
    {
        if (data[i] == '\n')
        {
            rec->countRows++;
            if (col > rec->maxRowLen) rec->maxRowLen = col;
            col = 0;
        }
        else
        {
            col++;
        }
    }
    if (col > 0)
    {
        rec->countRows++;
        if (col > rec->maxRowLen) rec->maxRowLen = col;
    }

    /* Parse regex into AST via libvlcregex */
    const char *pat = "[A-Za-z\\xC0-\\xD6\\xD9-\\xF6\\xF9-\\xFF]+";
    RegexAstResult astRes;
    RegexError astErr;
    if (!vlcregex_parse(pat, strlen(pat), &astRes, &astErr))
    {
        fprintf(stderr, "vlcregex parse error at col %d:%d: %s\n",
                astErr.firstColumn, astErr.lastColumn, astErr.message);
        munmap((void *)data, rec->countBytes);
        rec->countBytes = 0;
        return -1;
    }

    /* Word counting by evaluating AST */
    uint64_t offset = 0;
    while (offset < rec->countBytes)
    {
        int64_t wlen = ast_match_at(astRes.root, data, rec->countBytes, offset);
        if (wlen > 0)
        {
            rec->countWords++;
            if ((uint64_t)wlen > rec->maxWordLen)
            {
                rec->maxWordLen = (uint64_t)wlen;
                size_t copy = wlen < 1023 ? (size_t)wlen : 1023;
                memcpy(rec->longestWord, data + offset, copy);
                rec->longestWord[copy] = '\0';
            }
            offset += (uint64_t)wlen;
        }
        else
        {
            offset++;
        }
    }

    vlcregex_ast_free(&astRes);
    munmap((void *)data, rec->countBytes);
    return 0;
}

// gcc -Wall -W -std=c99 -O3 -I/usr/local/include -L/usr/local/lib my_utils.c words_vlcRegexLibrary.c -o words_vlcRegexLibrary -lvlcregex

// ./words_vlcRegexLibrary ~/AAA_DATA/mio.txt wi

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

    FindRec rec;
    memset(&rec, 0, sizeof(FindRec));

    clock_t c_start = clock();
    int ret = doCountVlcRegex(argv[1], &rec);
    clock_t c_end = clock();

    if (ret != 0)
        return 1;

    double time_taken = (double)(c_end - c_start) / CLOCKS_PER_SEC;

    printf(bShowItalianMsg ? MSG_REP_TIME_IT    : MSG_REP_TIME_EN,    time_taken);
    printf(bShowItalianMsg ? MSG_REP_BYTES_IT   : MSG_REP_BYTES_EN,   (unsigned long long)rec.countBytes);
    printf(bShowItalianMsg ? MSG_REP_ROWS_IT    : MSG_REP_ROWS_EN,    (unsigned long long)rec.countRows);
    printf(bShowItalianMsg ? MSG_REP_MAXROW_IT  : MSG_REP_MAXROW_EN,  (unsigned long long)rec.maxRowLen);
    printf(bShowItalianMsg ? MSG_REP_WORDS_IT   : MSG_REP_WORDS_EN,   (unsigned long long)rec.countWords);
    printf(bShowItalianMsg ? MSG_REP_MAXWLEN_IT : MSG_REP_MAXWLEN_EN, (unsigned long long)rec.maxWordLen);
    printf(bShowItalianMsg ? MSG_REP_LONGEST_IT : MSG_REP_LONGEST_EN, rec.longestWord);

    if (bShowHwInfo)
        PrintHardwareInfo(bShowItalianMsg);

    return 0;
}
