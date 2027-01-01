# HW3 - Static bytecode frequency analysis

## Implementation

The analyzer decodes Lama bytecode, identifies
jump targets and counts occurrences of instruction sequences
of length one and two.

- Instructions are compared by their encoded bytes, including operands.
- Jump targets and function entries break instruction sequences.
- Frequencies are sorted in descending order.
- Only observed sequences are included in the output.

The analysis is performed without executing the program.

## Example

[Sort.lama](../../third_party/Lama/performance/Sort.lama)
implements bubble sort on a list of 1000 integers.

The program is compiled to bytecode, disassembled and analyzed
using `lama-vm`.

## Reproduce results

Run from the [project root](../../README.md) in a prepared environment.

### Native

```bash
make run-analysis
```

### Docker

```bash
make docker-run CMD="make run-analysis"
```

## Results

Reference results are available in [reference/](reference/).

| File | Description |
|---|---|
| [Sort.bc](reference/Sort.bc) | Compiled bytecode |
| [Sort.disassembly](reference/Sort.disassembly) | Disassembled instructions |
| [Sort.analysis](reference/Sort.analysis) | Instruction sequence frequencies |

Generated results are stored in `build/analysis/` for native builds
and `build/docker/analysis/` for Docker builds.