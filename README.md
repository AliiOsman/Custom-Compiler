# Custom Jack Compiler

A multi-stage **Jack-to-VM compiler** written in C (`gcc`), implementing lexical analysis, recursive-descent parsing, two-pass symbol-table/scope management, and Hack/Nand2Tetris virtual machine code generation, complete with a `Makefile` build pipeline and stage-specific self-graders.

## Highlights

* **End-to-End Compiler Architecture:** Separates scanning (`lexer.c`), syntax parsing (`parser.c`), two-pass symbol/scope resolution (`symbols.c`), and compilation orchestration/VM emission (`compiler.c`).
* **Two-Pass Compilation Pipeline:** Uses `current_pass` (`1` and `2`) to collect classes, fields, statics, subroutines, and local counts before emitting `.vm` instructions (`function`, `call`, `push`/`pop`, labels, branching, and `return`).
* **Built-In OS Library Support:** Pre-populates Nand2Tetris OS classes (`Math`, `Array`, `Memory`, `Screen`, `Keyboard`, `Output`, `String`, `Sys`) during symbol table initialization.
* **Automated Stage Verification:** Includes standalone grader targets for Lexer, Parser, Symbol Table, and Code Generation.

## Grader & Test Results

| Stage / Grader | Score  | Notes |
| :--- | :---: |  :--- |
| **Lexer** | **20/20**  | Tokenization, literals, error tokens |
| **Parser** | **20/20**  | Verified across all 20 fixture files |
| **Symbol Table** | **7/10**  | Core var/class/OS checks pass; remaining mismatches on certain undeclared subroutine/member error cases |
| **Code Generation** | **16/20**  | Verified against `*_compiled` benchmarks (`ConvertToBin/Main.vm` segment mismatch and `Pong/Bat.vm` local count mismatch) |

## Repository Structure

```text
Custom-Compiler/
├── Makefile                 # Builds object files and stage grader binaries
├── src/
│   ├── lexer.c / lexer.h
│   ├── parser.c / parser.h
│   ├── symbols.c / symbols.h
│   └── compiler.c / compiler.h
├── graders/
│   ├── lexer/LexerGrader.c
│   ├── parser/ParserGrader.c
│   ├── symbols/SymbolGrader.c
│   └── codegen/CodeGrader.c
├── tests/
│   ├── fixtures/
│   │   ├── parser/          # Parser test .jack fixtures
│   │   └── symbols/         # Symbol-table test programs
│   └── programs/            # Multi-file Jack programs & *_compiled VM benchmarks
├── build/                   # Compiled .o objects and grader executables (gitignored)
└── archive/                 # Historical notes / backups

```

## Prerequisites

* **Compiler:** `gcc` with C99/C11 support
* **Build tool:** GNU `make`
* **OS / Environment:** Linux / GitHub Codespaces (POSIX `<dirent.h>` used for directory scanning)

## Building

From the repository root:

```bash
make clean && make all

```

Individual targets available in the `Makefile`:

* `make lexer` -> `build/lexer_grader`
* `make parser` -> `build/parser_grader`
* `make symbols` -> `build/symbols_grader`
* `make codegen` -> `build/codegen_grader`
* `make clean` -> removes `build/`

## Running the Graders

Run each grader from its corresponding test directory so relative fixture and benchmark paths resolve as expected:

```bash
# 1. Lexer grader (20/20)
(cd tests/fixtures/lexer && ../../../build/lexer_grader)

# 2. Parser grader (20/20)
(cd tests/fixtures/parser && ../../../build/parser_grader)

# 3. Symbol table grader (7/10)
(cd tests/fixtures/symbols && ../../../build/symbols_grader)

# 4. Code generation grader (16/20)
(cd tests/programs && ../../build/codegen_grader)

```


## Known Issues & Roadmap

* **Symbol Table (`7/10` -> `10/10`):** Tighten Pass 2 validation for undeclared subroutine/method identifiers and ensure `current_pass` linkage stays consistent across all targets without regressing the 20/20 parser.
* **Code Generation (`16/20` -> `20/20`):** `ConvertToBin/Main.vm`: Fix symbol lookup/segment resolution where a local variable resolved as `argument`. `Pong/Bat.vm`: Fix subroutine `var_count` tracking so `Bat.new` emits the expected local count.


* **Compiler Warnings:** Clean up `TEST` / `TEST_COMPILER` macro redefinitions and unused grader/parser variables for `-Wall -Wextra`-clean builds.

## Author
**Ali Osman** 