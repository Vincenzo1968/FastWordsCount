bin_PROGRAMS = words

words_SOURCES = words.c my_utils.c my_utils.h
words_CFLAGS = -Wall -W -std=c99 -O3 -funroll-loops

if BUILD_PCRE2
bin_PROGRAMS += words_pcre2 words_pcre2_JIT

words_pcre2_SOURCES = words_pcre2.c my_utils.c my_utils.h
words_pcre2_CFLAGS = -Wall -W -std=c99 -O3
words_pcre2_LDADD = -lpcre2-8

words_pcre2_JIT_SOURCES = words_pcre2.c my_utils.c my_utils.h
words_pcre2_JIT_CFLAGS = -Wall -W -std=c99 -O3 -DUSE_JIT
words_pcre2_JIT_LDADD = -lpcre2-8
endif

if BUILD_VLCREGEX
bin_PROGRAMS += words_vlcRegexLibrary words_vlc_JIT

words_vlcRegexLibrary_SOURCES = words_vlcRegexLibrary.c my_utils.c my_utils.h
words_vlcRegexLibrary_CFLAGS = -Wall -W -std=c99 -O3 $(VLCREGEX_CFLAGS)
words_vlcRegexLibrary_LDADD = $(VLCREGEX_LIBS)

words_vlc_JIT_SOURCES = words_vlcRegexLibrary.c my_utils.c my_utils.h
words_vlc_JIT_CFLAGS = -Wall -W -std=c99 -O3 -DUSE_JIT $(VLCREGEX_CFLAGS)
words_vlc_JIT_LDADD = $(VLCREGEX_LIBS)
endif
