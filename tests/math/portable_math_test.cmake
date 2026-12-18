# Compile the shared portable math source for the host and check that the
# double-precision API is really defined by it: the file is pure C with no
# hardware assumptions, so the host object is representative of every arch
# that links it.
execute_process(
    COMMAND ${ASTIA_C_COMPILER} -ffreestanding -fno-builtin
            -I${ASTIA_LIBC_SOURCE_DIR}/include
            -c ${ASTIA_LIBC_SOURCE_DIR}/src/math/portable/math.c
            -o ${ASTIA_OBJECT}
    RESULT_VARIABLE _status)
if (_status)
    message(FATAL_ERROR "compiling the portable math source failed")
endif ()

execute_process(
    COMMAND ${ASTIA_NM} -g --defined-only ${ASTIA_OBJECT}
    OUTPUT_VARIABLE _symbols
    RESULT_VARIABLE _status)
if (_status)
    message(FATAL_ERROR "reading symbols from ${ASTIA_OBJECT} failed")
endif ()

string(REPLACE "\n" ";" _lines "${_symbols}")

set(_defined)
foreach (_line IN LISTS _lines)
    string(REGEX MATCH " T ([A-Za-z_][A-Za-z0-9_]*)$" _match "${_line}")
    if (_match)
        list(APPEND _defined "${CMAKE_MATCH_1}")
    endif ()
endforeach ()

set(_expected
    sin cos tan asin acos atan atan2
    exp exp2 expm1 log log2 log10 log1p
    pow sqrt fabs floor ceil trunc round rint nearbyint
    fmod remainder remquo
    ldexp frexp modf scalbn ilogb logb
    hypot cbrt
    sinh cosh tanh
    erf erfc lgamma tgamma
    nextafter copysign fmax fmin fdim nan
    lround lrint llround llrint)

set(_expected_float
    acosf cosf sinf sqrtf powf expf logf fmodf floorf ceilf hypotf
    lroundf ilogbf fabsf)

set(_expected_long_double
    fabsl copysignl fmaxl fminl ceill cosl expl floorl fmodl frexpl
    ldexpl llroundl logl lroundl modfl powl roundl sinl sqrtl tanl truncl)

foreach (_set _expected _expected_float _expected_long_double)
    foreach (_name IN LISTS ${_set})
        list(FIND _defined "${_name}" _index)
        if (_index EQUAL -1)
            message(FATAL_ERROR
                    "portable math does not define ${_name}:\n${_symbols}")
        endif ()
    endforeach ()
endforeach ()

message(STATUS "portable math defines the double-precision API")
