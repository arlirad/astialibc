# Assemble the ARMv7 raw trap shim and check the ABI marshalling.
#
# The kernel trap ABI reads the six syscall arguments from r0-r5 (number in
# r7), but ARM EABI passes the fifth and sixth in the caller's stack argument
# slots.  The shim is assembly, so the contract is checked on the assembled
# object: the stacked arguments must land in r4/r5 and nothing may be
# written back to the stack slots.
execute_process(
    COMMAND ${ASTIA_C_COMPILER} --target=armv7-linux-gnueabihf -c
            ${ASTIA_RAW_SOURCE} -o ${ASTIA_RAW_OBJECT}
    RESULT_VARIABLE _status)
if (_status)
    message(FATAL_ERROR "assembling ${ASTIA_RAW_SOURCE} failed")
endif ()

execute_process(
    COMMAND ${ASTIA_OBJDUMP} -d ${ASTIA_RAW_OBJECT}
    OUTPUT_VARIABLE _text
    RESULT_VARIABLE _status)
if (_status)
    message(FATAL_ERROR "disassembling ${ASTIA_RAW_OBJECT} failed")
endif ()

# The number moves into r7 and the first three arguments shift down r0-r2.
foreach (_required "mov\tr7, r0" "mov\tr0, r1" "mov\tr1, r2" "mov\tr2, r3")
    if (NOT _text MATCHES "${_required}")
        message(FATAL_ERROR "armv7 raw trap shim lost '${_required}':\n${_text}")
    endif ()
endforeach ()

# Arguments four to six come from the stack slots (the push moved them up by
# 16 bytes) and the last two must be loaded into r4/r5, not stored back.
foreach (_required "ldr\tr3, \\[sp" "ldr\tr4, \\[sp" "ldr\tr5, \\[sp")
    if (NOT _text MATCHES "${_required}")
        message(FATAL_ERROR "armv7 raw trap shim lost '${_required}':\n${_text}")
    endif ()
endforeach ()

if (_text MATCHES "str\tr")
    message(FATAL_ERROR
            "armv7 raw trap shim writes arguments back to the stack:\n${_text}")
endif ()

if (NOT _text MATCHES "svc")
    message(FATAL_ERROR "armv7 raw trap shim lost the svc:\n${_text}")
endif ()

# r4/r5/r7 are callee-saved under AAPCS: the trap uses them, so both the
# save and the restore must be present.
if (NOT _text MATCHES "push\t{r4, r5, r7")
    message(FATAL_ERROR "armv7 raw trap shim does not save r4/r5/r7:\n${_text}")
endif ()
if (NOT _text MATCHES "pop\t{r4, r5, r7")
    message(FATAL_ERROR "armv7 raw trap shim does not restore r4/r5/r7:\n${_text}")
endif ()

message(STATUS "armv7 raw trap shim marshals r4/r5 and preserves the callee-saved set")
