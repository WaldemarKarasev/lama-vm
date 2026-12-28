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