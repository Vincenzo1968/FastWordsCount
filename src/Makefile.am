bin_PROGRAMS = words

words_SOURCES = words.c
words_CFLAGS = -Wall -W -std=c99 -O3 -funroll-loops

if BUILD_PCRE2
bin_PROGRAMS += words_pcre2
words_pcre2_SOURCES = words_pcre2.c
words_pcre2_CFLAGS = -Wall -W -std=c99 -O3
words_pcre2_LDADD = -lpcre2-8
endif
