#Imported compiler - rt sources

These files come from LLVM's compiler-rt builtins for PowerPC and are kept
verbatim except for repository formatting:

    <https://github.com/llvm/llvm-project/tree/main/compiler-rt/lib/builtins/ppc/>

Imported on 2026-12-17 from `main` via raw.githubusercontent.com, with the
matching support headers from `compiler-rt/lib/builtins/`:

| file            | upstream path                        | blob at import   |
| --------------- | ------------------------------------ | ---------------- |
| `DD.h`          | `builtins/ppc/DD.h`                  | `8f31a962fc77`   |
| `fixtfdi.c`     | `builtins/ppc/fixtfdi.c`             | `a97aaf095846`   |
| `fixunstfdi.c`  | `builtins/ppc/fixunstfdi.c`          | `8d53f372527a`   |
| `floatditf.c`   | `builtins/ppc/floatditf.c`           | `4c365418f082`   |
| `gcc_qadd.c`    | `builtins/ppc/gcc_qadd.c`            | `6e1e63cb530e`   |
| `gcc_qdiv.c`    | `builtins/ppc/gcc_qdiv.c`            | `35a3cbc3d3f8`   |
| `gcc_qmul.c`    | `builtins/ppc/gcc_qmul.c`            | `75f519aad6f0`   |
| `gcc_qsub.c`    | `builtins/ppc/gcc_qsub.c`            | `ac08120be0bd`   |

The `int_*.h` headers one directory up and the generic helpers
(`clzti2.c`, `divti3.c`, `floattidf.c`, `floatuntidf.c`, `int_to_fp.h`,
`int_to_fp_impl.inc`, `udivmodti4.c`, `udivti3.c`) came from `builtins/` in
the same import.  All of them carry
`SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception` except `DD.h`,
which upstream also ships without a license header;
it is covered by the same Apache - 2.0 WITH LLVM -
    exception terms as the rest of the      import.
