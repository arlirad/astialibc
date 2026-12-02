#include "internal/locale.h"

#include <langinfo.h>
#include <locale.h>
#include <stdlib.h>
#include <string.h>

static struct lconv c_locale = {.decimal_point      = ".",
                                .thousands_sep      = "",
                                .grouping           = "",
                                .int_curr_symbol    = "",
                                .currency_symbol    = "",
                                .mon_decimal_point  = "",
                                .mon_thousands_sep  = "",
                                .mon_grouping       = "",
                                .positive_sign      = "",
                                .negative_sign      = "",
                                .int_frac_digits    = (char) 127,
                                .frac_digits        = (char) 127,
                                .p_cs_precedes      = (char) 127,
                                .p_sep_by_space     = (char) 127,
                                .n_cs_precedes      = (char) 127,
                                .n_sep_by_space     = (char) 127,
                                .p_sign_posn        = (char) 127,
                                .n_sign_posn        = (char) 127,
                                .int_p_cs_precedes  = (char) 127,
                                .int_p_sep_by_space = (char) 127,
                                .int_n_cs_precedes  = (char) 127,
                                .int_n_sep_by_space = (char) 127,
                                .int_p_sign_posn    = (char) 127,
                                .int_n_sign_posn    = (char) 127};

static int locale_is_utf8 = 0;

static int name_is_utf8(const char* name) {
    for (const char* cursor = name; *cursor != '\0'; ++cursor) {
        /* Case-insensitive "utf", then a separator or the "8" of "utf8". */
        const char one   = (char) (cursor[1] | 0x20);
        const char two   = (char) (cursor[2] | 0x20);
        const char three = (char) (cursor[3] | 0x20);

        if ((cursor[0] | 0x20) == 'u' && one == 't' && two == 'f' &&
            (three == '-' || three == '8' || cursor[3] == '\0'))
            return 1;
    }

    return 0;
}

static const char* category_environment(int category) {
    switch (category) {
    case LC_COLLATE:
        return "LC_COLLATE";
    case LC_CTYPE:
        return "LC_CTYPE";
    case LC_MONETARY:
        return "LC_MONETARY";
    case LC_NUMERIC:
        return "LC_NUMERIC";
    case LC_TIME:
        return "LC_TIME";
    case LC_MESSAGES:
        return "LC_MESSAGES";
    default:
        return NULL;
    }
}

int __astia_locale_is_utf8(void) {
    return locale_is_utf8;
}

char* setlocale(int category, const char* locale) {
    if (category != LC_ALL && (category < LC_COLLATE || category > LC_MESSAGES))
        return NULL;

    if (locale == NULL)
        return locale_is_utf8 ? (char*) "C.UTF-8" : (char*) "C";

    if (locale[0] == '\0') {
        /* POSIX: LC_ALL, then the category variable, then LANG. */
        static const char* const order[]     = {"LC_ALL",     "LC_CTYPE",    "LC_TIME",
                                                "LC_COLLATE", "LC_MONETARY", "LC_NUMERIC",
                                                "LC_MESSAGES"};
        const char*              environment = getenv("LC_ALL");
        const char*              name        = category_environment(category);

        if (environment == NULL && name != NULL)
            environment = getenv(name);

        if (environment == NULL)
            environment = getenv("LANG");

        for (size_t i = 0; environment == NULL && i < sizeof order / sizeof order[0];
             ++i) {
            environment = getenv(order[i]);
        }

        locale = environment != NULL ? environment : "C";
    }

    if (strcmp(locale, "C") == 0 || strcmp(locale, "POSIX") == 0) {
        locale_is_utf8 = 0;

        return (char*) "C";
    }

    if (name_is_utf8(locale)) {
        locale_is_utf8 = 1;

        return (char*) "C.UTF-8";
    }

    return NULL;
}

struct lconv* localeconv(void) {
    return &c_locale;
}

/*
 * The C locale is fully specified, so langinfo has a fixed answer.  CODESET
 * is the one programs actually branch on: Astia's environment is ASCII.
 */
static char* const c_langinfo[] = {
    [CODESET]     = "ANSI_X3.4-1968",
    [D_T_FMT]     = "%a %b %e %H:%M:%S %Y",
    [D_FMT]       = "%m/%d/%y",
    [T_FMT]       = "%H:%M:%S",
    [T_FMT_AMPM]  = "%I:%M:%S %p",
    [AM_STR]      = "AM",
    [PM_STR]      = "PM",
    [DAY_1]       = "Sunday",
    [DAY_2]       = "Monday",
    [DAY_3]       = "Tuesday",
    [DAY_4]       = "Wednesday",
    [DAY_5]       = "Thursday",
    [DAY_6]       = "Friday",
    [DAY_7]       = "Saturday",
    [ABDAY_1]     = "Sun",
    [ABDAY_2]     = "Mon",
    [ABDAY_3]     = "Tue",
    [ABDAY_4]     = "Wed",
    [ABDAY_5]     = "Thu",
    [ABDAY_6]     = "Fri",
    [ABDAY_7]     = "Sat",
    [MON_1]       = "January",
    [MON_2]       = "February",
    [MON_3]       = "March",
    [MON_4]       = "April",
    [MON_5]       = "May",
    [MON_6]       = "June",
    [MON_7]       = "July",
    [MON_8]       = "August",
    [MON_9]       = "September",
    [MON_10]      = "October",
    [MON_11]      = "November",
    [MON_12]      = "December",
    [ABMON_1]     = "Jan",
    [ABMON_2]     = "Feb",
    [ABMON_3]     = "Mar",
    [ABMON_4]     = "Apr",
    [ABMON_5]     = "May",
    [ABMON_6]     = "Jun",
    [ABMON_7]     = "Jul",
    [ABMON_8]     = "Aug",
    [ABMON_9]     = "Sep",
    [ABMON_10]    = "Oct",
    [ABMON_11]    = "Nov",
    [ABMON_12]    = "Dec",
    [ERA]         = "",
    [ERA_D_FMT]   = "",
    [ERA_D_T_FMT] = "",
    [ERA_T_FMT]   = "",
    [ALT_DIGITS]  = "",
    [RADIXCHAR]   = ".",
    [THOUSEP]     = "",
    [YESEXPR]     = "^[yY]",
    [NOEXPR]      = "^[nN]",
    [CRNCYSTR]    = "",
};

char* nl_langinfo(nl_item item) {
    size_t count = sizeof c_langinfo / sizeof c_langinfo[0];

    if (item == CODESET)
        return locale_is_utf8 ? (char*) "UTF-8" : c_langinfo[CODESET];

    if (item < 0 || (size_t) item >= count || c_langinfo[item] == NULL)
        return (char*) "";

    return c_langinfo[item];
}
