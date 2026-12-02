#pragma once

/* Nonzero when LC_CTYPE selects a UTF-8 codeset.  The multibyte helpers in
   wchar.c switch on it; <locale.h> hides the setter behind setlocale(). */
int __astia_locale_is_utf8(void);
