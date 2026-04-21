# CS4031 - Compiler Construction - Assignment 03
## Bottom-Up Parser: SLR(1) and LR(1)

### Team Members
- Roll Number 1: `XXXX`
- Roll Number 2: `XXXX`
- Section: `X`

---

## Language
**C++17**

---

## Project Structure
```
.
├── src/
│   ├── main.cpp           # Entry point & CLI
│   ├── grammar.h/cpp      # CFG reading, augmentation, FIRST/FOLLOW
│   ├── items.h/cpp        # LR(0) & LR(1) item sets / canonical collections
│   ├── parsing_table.h/cpp# SLR(1) & LR(1) table construction + conflict detection
│   ├── slr_parser.h/cpp   # SLR(1) parser (build + parse)
│   ├── lr1_parser.h/cpp   # LR(1) parser  (build + parse)
│   ├── stack.h/cpp        # Parser stack with tree-node tracking
│   └── tree.h/cpp         # Parse tree data structure + printer
├── input/
│   ├── grammar1.txt           # Simple arithmetic expressions
│   ├── grammar2.txt           # Extended expressions (+, -, *, /)
│   ├── grammar3.txt           # Minimal expression grammar
│   ├── grammar_with_conflict.txt  # Classic SLR conflict, solvable by LR(1)
│   ├── input_valid.txt        # Valid test strings for grammar1
│   ├── input_invalid.txt      # Invalid test strings (rejected)
│   └── input_conflict_valid.txt   # Valid inputs for conflict grammar
├── output/                    # Auto-generated output files
├── docs/
│   └── report.pdf
├── Makefile
└── README.md
```

---

## Compilation

### Prerequisites
- g++ (version 8 or later, supporting C++17)
- make

### Build
```bash
make
```
This produces the `parser` executable.

---

## Running the Parser

### Syntax
```bash
./parser --slr  <grammar_file> [input_file]
./parser --lr1  <grammar_file> [input_file]
./parser --both <grammar_file> [input_file]
```

| Mode     | Description                                |
|----------|--------------------------------------------|
| `--slr`  | Run only the SLR(1) parser                 |
| `--lr1`  | Run only the LR(1) parser                  |
| `--both` | Run both parsers and show comparison       |

If no `input_file` is provided, the parser enters **interactive mode** — type input strings manually.

---

## Example Commands

```bash
# Build
make

# Run SLR(1) on grammar1 with valid inputs
./parser --slr input/grammar1.txt input/input_valid.txt

# Run LR(1) on grammar1 with valid inputs
./parser --lr1 input/grammar1.txt input/input_valid.txt

# Run both parsers and compare
./parser --both input/grammar1.txt input/input_valid.txt

# Demonstrate SLR(1) conflict resolved by LR(1)
./parser --both input/grammar_with_conflict.txt input/input_conflict_valid.txt

# Test invalid strings
./parser --slr input/grammar1.txt input/input_invalid.txt

# Interactive mode (no input file)
./parser --slr input/grammar1.txt

# Make shortcuts
make run-slr
make run-lr1
make run-both
make run-conflict
make run-all
```

---

## Input Grammar File Format

- One or more productions per line
- Format: `NonTerminal -> alt1 | alt2 | ...`
- Use `->` as the arrow symbol
- Use `|` to separate alternatives
- Terminals: lowercase identifiers, operators, keywords (e.g., `id`, `+`, `*`, `(`)
- Non-terminals: **Multi-character names starting with uppercase** (e.g., `Expr`, `Term`, `Factor`)
- Single-character non-terminals (`E`, `T`, `F`) are **NOT allowed**
- Epsilon: use `epsilon` or `@`
- Lines beginning with `#` are comments

### Example grammar file
```
Expr -> Expr + Term | Term
Term -> Term * Factor | Factor
Factor -> ( Expr ) | id
```

---

## Input String File Format

- One input string per line
- Tokens must be **space-separated**
- Lines beginning with `#` are comments

### Example
```
id + id * id
( id + id ) * id
```

---

## Output Files (written to `output/`)

| File                    | Contents                                |
|-------------------------|-----------------------------------------|
| `augmented_grammar.txt` | Augmented grammar with S' production   |
| `slr_items.txt`         | LR(0) canonical item sets               |
| `slr_parsing_table.txt` | SLR(1) parsing table                   |
| `slr_trace.txt`         | Step-by-step SLR(1) parse trace        |
| `lr1_items.txt`         | LR(1) canonical item sets with lookaheads |
| `lr1_parsing_table.txt` | LR(1) parsing table                    |
| `lr1_trace.txt`         | Step-by-step LR(1) parse trace         |
| `parse_trees.txt`       | Parse trees for accepted strings        |
| `comparison.txt`        | SLR vs LR(1) comparison summary         |

---

## Memory Check (Valgrind)
```bash
make valgrind
```

---

## Known Limitations
- Non-terminals must be multi-character (per assignment spec)
- Conflict resolution defaults to shift-over-reduce for SLR(1) conflicts
- Extremely large grammars may be slow due to LR(1) state explosion
