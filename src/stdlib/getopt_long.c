#include <getopt.h>
#include <string.h>

/*
 * astia libc — getopt_long and getopt_long_only.
 *
 * The short-option machinery lives in getopt.c; this file adds the GNU long
 * form on top of the same optind/optarg state.  Matching honours unique
 * abbreviations and "--name=value"; single-dash long options are accepted by
 * getopt_long_only, which otherwise falls back to the short parser.
 */

static void report(int missing, const char* name) {
    static const char missing_prefix[] = "getopt: option requires an argument -- '";
    static const char unknown_prefix[] = "getopt: unrecognized option '--";
    static const char suffix[]         = "'\n";

    const char* prefix = missing ? missing_prefix : unknown_prefix;

    size_t length = 0;

    while (prefix[length] != '\0') {
        ++length;
    }

    (void) write(STDERR_FILENO, prefix, length);
    (void) write(STDERR_FILENO, name, strlen(name));
    (void) write(STDERR_FILENO, suffix, sizeof suffix - 1);
}

static int long_option(int argc, char* const argv[], const char* optstring,
                       const struct option* longopts, int* longindex, int long_only) {
    const char* argument;
    const char* name;
    const char* equals;

    const struct option* match = NULL;

    size_t length;
    int    index     = -1;
    int    ambiguous = 0;

    if (optind == 0) {
        /* GNU getopt contract: 0 means "start over".  getopt() does the full
           reset when the short parser runs; a fresh scan starts here. */
        optind = 1;
    }

    if (optind >= argc || argv[optind] == NULL)
        return -1;

    argument = argv[optind];

    if (argument[0] != '-' || argument[1] == '\0')
        return -1;

    if (!long_only || argument[1] != '-') {
        if (argument[1] != '-')
            return getopt(argc, argv, optstring);

        if (argument[2] == '\0') {
            ++optind;

            return -1;
        }
    }

    name   = argument + (long_only && argument[1] != '-' ? 1 : 2);
    equals = strchr(name, '=');
    length = equals != NULL ? (size_t) (equals - name) : strlen(name);

    for (int i = 0; longopts[i].name != NULL; ++i) {
        if (strncmp(longopts[i].name, name, length) != 0)
            continue;

        if (strlen(longopts[i].name) == length) {
            match     = &longopts[i];
            index     = i;
            ambiguous = 0;

            break;
        }

        if (match != NULL) {
            ambiguous = 1;
        }
        else {
            match = &longopts[i];
            index = i;
        }
    }

    if (match == NULL || ambiguous) {
        if (match == NULL && long_only && argument[1] != '-')
            return getopt(argc, argv, optstring);

        optopt = 0;

        if (opterr != 0 && (optstring == NULL || optstring[0] != ':'))
            report(0, name);

        ++optind;

        return '?';
    }

    if (equals != NULL) {
        optarg = (char*) equals + 1;
    }
    else if (match->has_arg == required_argument) {
        if (optind + 1 >= argc) {
            optopt = match->val;

            if (opterr != 0 && (optstring == NULL || optstring[0] != ':'))
                report(1, match->name);

            ++optind;

            return optstring != NULL && optstring[0] == ':' ? ':' : '?';
        }

        optarg = argv[++optind];
    }
    else {
        optarg = NULL;
    }

    ++optind;

    if (longindex != NULL)
        *longindex = index;

    if (match->flag != NULL) {
        *match->flag = match->val;

        return 0;
    }

    return match->val;
}

int getopt_long(int argc, char* const argv[], const char* optstring,
                const struct option* longopts, int* longindex) {
    return long_option(argc, argv, optstring, longopts, longindex, 0);
}

int getopt_long_only(int argc, char* const argv[], const char* optstring,
                     const struct option* longopts, int* longindex) {
    return long_option(argc, argv, optstring, longopts, longindex, 1);
}
