/*
 * Run the ELF init/fini arrays.
 *
 * GCC's crtbegin.o registers frame/unwind setup through .init_array, and every
 * C++ translation unit with a global constructor puts it there too.  Astia's
 * crt0 calls these before main and registers the fini walk with atexit(), so
 * constructors and destructors behave like they do on a hosted system.
 */

typedef void (*init_function)(void);

extern init_function __preinit_array_start[];
extern init_function __preinit_array_end[];
extern init_function __init_array_start[];
extern init_function __init_array_end[];
extern init_function __fini_array_start[];
extern init_function __fini_array_end[];

void __astia_run_init_array(void) {
    init_function* entry;

    for (entry = __preinit_array_start; entry < __preinit_array_end; ++entry)
        (*entry)();

    for (entry = __init_array_start; entry < __init_array_end; ++entry)
        (*entry)();
}

void __astia_run_fini_array(void) {
    init_function* entry = __fini_array_end;

    while (entry != __fini_array_start) {
        --entry;
        (*entry)();
    }
}
