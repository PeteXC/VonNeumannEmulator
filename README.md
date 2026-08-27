# VonNeumannEmulator

## Introduction

This was submitted as a coursework for the ELEC2204 module for a MEng Electronic Engineering at the University of Southampton.

It emulates a small Von Neumann architecture computer: a CPU (PC, IR, MAR, MDR, ALU with X/Y registers and an accumulator) connected to a single 32-cell memory that holds both instructions and data. Every fetch/decode/execute step is printed so you can watch the machine work.

The project now also ships with **vnc**, a compiler for a small high level language that targets this machine.

## Building

```
./install.sh
```

This builds two executables with g++ (installing gcc via brew on macOS if needed):

- `emulator` – the Von Neumann machine
- `vnc` – the compiler

Alternatively use CMake: `cmake -S . -B build && cmake --build build` (targets `CompEngProj` and `vnc`).

## Usage

### Interactive

Run `./emulator` with no arguments to get the menu: run one of the built-in example programs, type a program into memory by hand, or load a compiled program from a file.

### Compile and run a program

```
./vnc examples/countdown.vn        # produces examples/countdown.vnm
./emulator examples/countdown.vnm  # runs it
```

## The language

```
# comments start with a hash
let x = 7              # declare a variable (becomes a VAR memory cell)
let y = x + 6 - 2      # expressions evaluate strictly left to right (no precedence)
y = y * x              # assign to an already declared variable

loop:                  # a label
goto loop              # unconditional jump
ifnz goto loop         # jump if the accumulator is not zero
                       # (i.e. if the last arithmetic result was not zero)
halt                   # stop the machine
```

Values are the machine's native two-digit decimal cells, so everything must stay in 0–99. Supported operators: `+ - * / %`. See `examples/` for working programs.

The compiler output is a plain-text memory image (one `ADDRESS INSTRUCTION` pair per line, `#` comments allowed) with the generated code first and the variable/literal cells after it, so you can read exactly what will be loaded into memory:

```
00 LOD05    # x = x - 1
01 SUB06
02 STO05
03 JNZ00    # ifnz goto loop
04 HLT##    # halt
05 VAR05    # x
06 VAR01    # literal 1
```

## Instruction set

Instructions are `OPCODE` (3 chars) + a two-digit address operand (`CPY`/`MOV` take two).

| Opcode | Meaning |
|--------|---------|
| `NOP##` | No operation |
| `VARnn` | A data cell holding the value nn |
| `LODxx` | Load the variable at address xx into ALU X |
| `ADDxx` / `SUBxx` / `MULxx` / `DIVxx` / `MODxx` | Accumulator = ALU X (op) variable at xx |
| `ADXxx` / `SBXxx` / `MLXxx` / `DVXxx` / `MDXxx` | Accumulator = Accumulator (op) variable at xx |
| `STOxx` | Store the accumulator as a VAR at address xx |
| `CPYxxyy` | Copy the variable at xx to yy |
| `MOVxxyy` | Move the variable at xx to yy (xx becomes NOP) |
| `JMPxx` | Jump to address xx |
| `JNZxx` | Jump to address xx if the accumulator is not zero |
| `HLT##` | Halt |

A safety limit of 100 jumps guards against infinite loops.
