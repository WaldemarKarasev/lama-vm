# HW2 - Iterative interpreter for Lama 1.20

## Example

For example was used [condition.lama](../../tests/examples/condition/condition.lama) reads an integer and prints `1` for positive values and `0` otherwise.

The example demonstrates:

- Bytecode generation using `lamac -b`.
- Disassembly comparison between `byterun` and `lama-vm`.
- Conditional branching and execution with inputs `5` and `-1`.

## Results

Reference results are available in [reference/](reference/).
Running the script generates new results in `logs/`, allowing
comparison with the reference results.

## Reproduce results

Run from the [project root](../../README.md) in a prepared environment.

### Native

```bash
./doc/hw2/collect-logs.sh
```

### Docker

```bash
make docker-run CMD="./doc/hw2/collect-logs.sh"
```

The default build type is `Release`. Pass `Debug` as the first
argument to use a debug build.

## Results

|                       File                            |    Description    |
|-------------------------------------------------------|-------------------|
| [condition.bc](logs/condition.bc)                     | Compiled bytecode with lamac |
| [condition.byterun.logs](logs/condition.byterun.logs) | `byterun` disassembly |
| [condition.lama-vm-disassemble.logs](logs/condition.lama-vm-disassemble.logs) | `lama-vm` disassembly |
| [condition.lama-vm-run.logs](logs/condition.lama-vm-run.logs)     | `lama-vm` execution output |
| [regression.log](logs/regression.log) | Regression test results   |
| [benchmark.log](logs/benchmark.log)   | CPU model, build type and execution time comparison between `lamac -i` and `lama-vm` |