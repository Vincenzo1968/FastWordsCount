AC_PREREQ([2.69])
AC_INIT([FastWordsCount], [1.0.0], [vincenzolocicero68@gmail.com])
AM_INIT_AUTOMAKE([-Wall -Werror foreign])


: ${CFLAGS="-O3"}
AC_PROG_CC
PKG_PROG_PKG_CONFIG

# Aggiunge /usr/local ai percorsi di ricerca standard su Linux
CPPFLAGS="$CPPFLAGS -I/usr/local/include"
LDFLAGS="$LDFLAGS -L/usr/local/lib"

# Verifica obbligatoria di vlcOptionParser
AC_CHECK_HEADERS([vlcoptParser.h], [], [
    AC_MSG_ERROR([vlcoptParser.h not found! Please install vlcOptionParser first.])
])
AC_CHECK_LIB([vlcOptionParser], [vlcopt_InitParser], [], [
    AC_MSG_ERROR([libmyoptParser not found! Please install vlcOptionParser first.])
])

# Verifica opzionale di PCRE2 (per compilare words_pcre2 se disponibile)
AC_CHECK_LIB([pcre2-8], [pcre2_compile_8], [have_pcre2=yes], [have_pcre2=no])
AM_CONDITIONAL([BUILD_PCRE2], [test "x$have_pcre2" = "xyes"])

PKG_CHECK_MODULES([VLCREGEX], [vlcregex], [have_vlcregex=yes], [
    AC_CHECK_HEADERS([vlcregex/vlcregex.h], [have_vlcregex_h=yes], [have_vlcregex_h=no])
    AC_CHECK_LIB([vlcregex], [vlcregex_parse], [have_vlcregex=$have_vlcregex_h; VLCREGEX_LIBS="-lvlcregex"], [have_vlcregex=no])
])
AM_CONDITIONAL([BUILD_VLCREGEX], [test "x$have_vlcregex" = "xyes"])

AC_CONFIG_HEADERS([config.h])
AC_CONFIG_FILES([Makefile src/Makefile])
AC_OUTPUT
