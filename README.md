# lama-vm

A C++20 iterative interpreter and disassembler for Lama 1.20 stack-machine bytecode. 

## Homework Reports
- **[HW2 report](doc/hw2/README.md)**
- **[HW3 report](doc/hw3/README.md)**

## Quick start with Docker

Use an x86-64 Linux host, Git, Make and Docker. 
Run the following commands in a terminal. The initial setup needs network access:

```bash
git clone --recurse-submodules https://github.com/WaldemarKarasev/lama-vm.git
cd lama-vm
make docker-build
```

Create and enter the dev container:
```bash
make docker-shell
```

Inside the container at `/workspace` directory:

```bash
make configure-env
make test
```

The first command prepares the OCaml environment for Lama's dependencies.
The second runs CTest and the top-level regression suite from `third_party/Lama` repository.


## Native build

On Ubuntu 24.04 amd64 run following commands to build and run project:
```bash
sudo apt-get update
sudo apt-get install -y --no-install-recommends \
    build-essential g++-multilib cmake git ca-certificates opam \
    m4 rsync pkg-config libpcre2-dev xxd
git submodule update --init --recursive
opam init --bare -y   # only for a new native opam installation
make configure-env
make                  # builds all dependencies and lama-vm
make test
```

## Command reference

Run Make in the repository root. The default mode is Debug. Append `MODE=Release` for performance measurements runs.

| Command | Effect |
|---|---|
| `make docker-build` | Build the Ubuntu 24.04 development image with system dependencies. |
| `make docker-shell` | Start an interactive Bash session in the mounted checkout. |
| `make docker-run CMD="make test"` | Run one command in a fresh container using the persisted environment. |
| `make docker-stop` | Stop the named container from a second host terminal. |
| `make configure-env` | Initialize submodules and install the OCaml dependencies. |
| `make` | Build Lama tools, runtime and VM. |
| `make build-lamac` | Build the Lama compiler. |
| `make build-runtime` | Build the 32-bit static library `runtime.a`. |
| `make build-byterun` | Build the Lama disassembler and its runtime. |
| `make build-lama` | Build lamac, runtime and byterun. |
| `make configure` | Generate the CMake build tree and compilation database. |
| `make build-vm` | Build runtime, configure CMake and compile the VM and enabled tests. |
| `make test-vm` | Run GoogleTest units and precompiled example programs through CTest. |
| `make test-regression` | Compile and compare top-level Lama regression cases. |
| `make test-regression-full` | Also include `expressions/` and `deep-expressions/`. |
| `make test` | Attempt both CTest and the top-level regression suite, continuing after a failure. |
| `make run-benchmark` | Compare lamac -i and the VM on top-level programs, using Release by default. |
| `make format` / `make format-check`   | Rewrite or check C/C++ sources under app, tests and vm. |
| `make clean` | Delete the entire `build/` tree and clean Lama runtime and byterun. This includes both default build trees. |
| `make run-analysis`                   | Compile and analyze Lama programs. |


## CLI usage

### Execute bytecode

```bash
./build/app/lama-vm example.bc
```

### Disassemble bytecode

```bash
./build/app/lama-vm --disassemble example.bc
```

Prints instruction and instruction pair frequencies in descending order.

### Analyze bytecode

```bash
./build/app/lama-vm --analyze example.bc
```

Prints the frequencies of individual instructions and instruction pairs sorted by decreasing frequency.


## Bytecode format

Lama 1.20 bytecode files (`.bc`) consist of four consecutive sections:

| Section        | Size (bytes) | Description |
|----------------|--------------|-------------|
| Header         | 12           | File metadata |
| Public symbols | 8 × N        | Public symbol entries |
| String table   | S            | Null-terminated strings |
| Code           | Variable     | Instructions followed by `0xFF` |
| End            | 1            | `0xFF` |

All 32-bit integers use native byte order (little-endian on x86).
Sections and instructions have no alignment padding.

### Header

| Offset | Type | Description |
|--------|------|-------------|
| `0x00` | int32 | String table size in bytes (S) |
| `0x04` | int32 | Number of global variables |
| `0x08` | int32 | Number of public symbols (N) |

### Public symbols

Each entry consists of two 32-bit integers.

| Field | Description |
|-------|-------------|
| Name offset | Byte offset into the string table |
| Code offset | Byte offset into the code section |

### String table

A sequence of null-terminated strings containing symbol names and string literals.

### Code

A sequence of variable-length instructions. Each instruction consists
of a one-byte opcode followed by optional operands.

Jump and call targets are byte offsets relative to the beginning
of the code section.

The code section ends with `0xFF`.