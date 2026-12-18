# Imported compiler-rt sources

These files come from LLVM's compiler-rt builtins and are kept verbatim except
for repository formatting:

<https://github.com/llvm/llvm-project/tree/main/compiler-rt/lib/builtins/>

Imported on 2026-12-17 from `main` via raw.githubusercontent.com; every file matched llvm-project `main` at import (the earlier per-file blob table was dropped as the set grew).

## PowerPC-specific (`builtins/ppc/`)

| file             | upstream path             |
| ---------------- | ------------------------- |
| `DD.h`           | `ppc/DD.h`                |
| `fixtfdi.c`      | `ppc/fixtfdi.c`           |
| `fixunstfdi.c`   | `ppc/fixunstfdi.c`        |
| `fixunstfti.c`   | `ppc/fixunstfti.c`        |
| `floatditf.c`    | `ppc/floatditf.c`         |
| `floattitf.c`    | `ppc/floattitf.c`         |
| `fixtfti.c`      | `ppc/fixtfti.c`           |
| `floatunditf.c`  | `ppc/floatunditf.c`       |
| `gcc_qadd.c`     | `ppc/gcc_qadd.c`          |
| `gcc_qdiv.c`     | `ppc/gcc_qdiv.c`          |
| `gcc_qmul.c`     | `ppc/gcc_qmul.c`          |
| `gcc_qsub.c`     | `ppc/gcc_qsub.c`          |

## Generic helpers (`builtins/`)

`clzti2.c`, `divti3.c`, `floattidf.c`, `floatuntidf.c`, `int_div_impl.inc`,
`int_to_fp.h`, `int_to_fp_impl.inc`, `udivmodti4.c`, `udivti3.c`, plus the
support headers `int_lib.h`, `int_types.h`, `int_math.h`, `int_util.h` and
`int_endianness.h` one directory up.

`math.c` is Astia's own: it defines the `<math.h>` symbols the compiler would
otherwise lower inline, for code built with `-fno-builtin`.

Every imported file carries `SPDX-License-Identifier: Apache-2.0 WITH
LLVM-exception` except `DD.h`, which upstream also ships without a license
header; it is covered by the same Apache-2.0 WITH LLVM-exception terms as the
rest of the import.
