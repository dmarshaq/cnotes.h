# cnotes.h — Single Header C Meta-Programming Library

**A header-only library for building C meta programs, static analysis tools, and source transformation pipelines — operating directly on pre-processed `.i` files.**

![License](https://img.shields.io/badge/License-MIT-blue)
![C](https://img.shields.io/badge/C-blue)

> [!WARNING]
> **Initial development.** This library does not yet implement its full scope, and APIs may change without notice. Not recommended for production use or for your serious projects.

---

## :pushpin: Overview

`cnotes.h` is a self-contained, single-header C library that parses pre-processed C translation units (`.i` files), builds a typed Abstract Syntax Tree, resolves symbols and bindings, and evaluates constant expressions — all within a single `#include`. It is designed for authors who need code generation and introspection capabilities without too much complexity and overhead. Aiming to give practical tools for various meta-programming techniques that utilize transformation and introspection of C source at compile time.

The library is influenced by the design philosophy of [`stb`](https://github.com/nothings/stb) and [`nob`](https://github.com/tsoding/nob.h): easy integration with no dependencies, no giant build systems, just one file.

The library core meta-programming ideas are also heavily inspired by Jai Programming Language.

> [!IMPORTANT]
> **Above all**, `cnotes.h` is a personal learning project. I use it myself and I built it to explore how language parsing, source transformation and meta-programming work under the hood. It's shared openly in case others find it useful or interesting.

---

## :dart: Goal

`cnotes.h` aims to integrate with major C compilers — GCC, Clang, and MSVC —
understanding each compiler's syntax and extensions, while staying compatible
with mostly C99 standard, bringing some features that seem fit from C11, C17 and C23.

### :clipboard: Current Status

**Compiler support:** GCC (partial) · Clang (not started) · MSVC (not started)

GCC support currently covers core C99+ and some GNU extensions. Clang and
MSVC are not yet started. Each compiler's extensions and language features
add complexity, so support is being added incrementally rather than all at once.

Following is the list of features that are still not implemented, but will be in the future.

> [!NOTE]
> This list might NOT include every feature that was not implemented, and can be added to as they are discovered or suggested.

 -  **Empty structs and unions**, e.g. `struct S {};`.
 -  **Bit-field layout.** Bit-fields are parsed, but their width doesn't affect size and offsets. Unnamed bit-fields are not supported.
 -  **Flexible Array Member initialization and `offsetof` into its elements.**
 -  **_Complex types.**
 -  **_Generic selections.**
 -  **_Alignas.**
 -  **Binary integer literals.**
 -  **Control flow correctness checking.** `goto` to an undefined label, `break`, `continue` and `case` outside of their statements, duplicate `case` values and `return` type mismatch are not diagnosed.
 -  **GNU statement expressions, nested functions, labels as values, `case` ranges, `a ?: b`, `__label__`, `__auto_type` and casts to union.**
 -  **GNU 128-bit types**, `__int128` and `__float128`.
 -  **GNU attributes that affect type layout.** `packed` works before the tag name and on members, but is ignored after the closing brace. `aligned` and `mode` are parsed, but don't change the type, and `vector_size` types are treated as opaque.
 -  **Most of GNU `__builtin_*` functions.** They are treated as opaque and reported with a warning.
 -  **MSVC Specific compiler extensions.**
 -  **Full implementation layer of macro pre-processing, to be free from compiler specific macro expansions.**
 -  **Full Type Table serialization into .i file for Cn_Type introspection.**
 -  **CFG, Control-Flow Graph construction and analysis interface for the advanced meta-programming.**

Following is the list of features that are not currently supported and probably won't be implemented.

 -  **Most of C23**, including `constexpr`, `auto` type inference, `nullptr`, `_BitInt`, `typeof_unqual`, digit separators, unnamed parameters in function definitions, labels before declarations, and keyword spellings like `bool`, `true`, `alignas` and `static_assert`.
 -  **_Atomic.**
 -  **_Thread_local** and GNU `__thread`.
 -  **K&R-style function definitions.**

---

## :bulb: Quick Start

The only file needed in your project from this repository is [cnotes.h](https://github.com/dmarshaq/cnotes.h/blob/main/cnotes.h). The rest of the files you create by yourself and customize how everything runs in your own build system.

`cnotes.h` is built around a fixed processing pipeline that enables
AST-level introspection and code modification:

```mermaid
flowchart TD
    A["Source file (.c)"] -->|compiler pre-processor| B["Translation unit (.i)"]
    B -->|"cnotes.h: meta program hooks,\nAST inspection & modification"| C["Modified translation unit (.i)"]
    C -->|compiler| D["Target binary"]
```

:mag_right: **Examples:** If you want to jump straight into playable code — see [how_to](https://github.com/dmarshaq/cnotes.h/tree/main/how_to)

### :hammer_and_wrench: Manual Setup

Below is the manual workflow of how meta program is built and ran on the source file.

#### 1. Obtain the header
Copy `cnotes.h` into your project. No other files are required.

#### 2. Pre-process your source file
`cnotes.h` operates on **pre-processed** `.i` files — macros must already be
expanded for the library to parse C files correctly. Use your compiler's
pre-processor:

```sh
# GCC
# Pre-processing my_main.c
gcc -E -o my_main.i my_main.c
```

#### 3. Write your meta program
In **exactly one** translation unit, define `CN_IMPLEMENTATION` before the
include. Every other file that uses the API includes the header normally.

This means two `.c` files: one meta program file that defines and uses
`cnotes.h`, and the main file the meta program will process.

```c
// `meta.c` is the one file that holds implementation of `cnotes.h`
// sets everything up and performs operations on the `my_main.i` file.
#define CN_IMPLEMENTATION
#include "cnotes.h"

int main(void) {
    // Initialization, passing input file.
    Cn_Translation_Unit tu = {0};
    if (!cn_tu_init(&tu, "my_main.i")) return 1;

    // Processing translation unit.
    if (cn_tu_process(&tu) != 0) {
        fprintf(stderr, "Processing failed with %ld error(s)\n", tu.data.error_count);
        cn_tu_free(&tu);
        return 1;
    }

    // Freeing everything.
    cn_tu_free(&tu);
    return 0;
}
```

#### 4. Build and run

```sh
# GCC
# Compiling meta program
gcc -Wextra -Wall -std=c99 -o meta meta.c

# Running meta program
./meta

# Compiling meta processed my_main.i
gcc -Wextra -Wall -std=c99 -o my_main my_main.i

# Running program
./my_main
```

---

:seedling: Suggestions are welcome! The project is still in early development, so I'm keeping a close eye on its direction. Not every change may be merged, but every idea is appreciated.
