# FTLC: slow copies of structs holding several `__m256`

When a struct of three `__m256` is passed and returned by value through small inline functions, FTLC 0.4.22 copies it between stack slots 8 bytes at a time. The result is correct, but this loop runs about 13 to 15 times slower than with GCC.

[`vector-struct-copies.c`](vector-struct-copies.c) is self-contained and needs a CPU with AVX2.

## Build and run

```sh
ftlc -O3 vector-struct-copies.c -o ftlc.exe
gcc -O2 -mavx2 vector-struct-copies.c -o gcc.exe
./ftlc.exe
./gcc.exe
```

## Results

| Compiler | Time per point | Printed value |
| --- | --- | --- |
| FTLC 0.4.22 | 68 to 84 ns | -1.91507 |
| GCC 15.2.0 | 5.2 to 5.9 ns | -1.91507 |

Expected: a time close to GCC's. The time varies between runs and machines.

## Generated code for `solve`

Counted from `objdump -d`, with `-g` added to both builds to get symbols:

| | FTLC 0.4.22 | GCC 15.2.0 |
| --- | --- | --- |
| 8-byte `mov` loads and stores | 396 | 0 |
| AVX add, subtract and multiply | 42 | 42 |
| Stack frame (`sub` from `rsp`) | 2,376 bytes | 152 bytes |

Both do the same vector maths. The difference is the copying: FTLC moves the vectors through general-purpose registers, for example:

```asm
mov    0x50(%rdi),%r11
mov    %r11,0x30(%rsp)
mov    0x58(%rdi),%r11
mov    %r11,0x28(%rsp)
mov    0x60(%rdi),%r11
mov    %r11,0xa0(%rsp)
```

## Tested with

- Windows 11, x86-64, AMD Ryzen 9 5900X
- `ftlc 0.4.22 (x64-windows, experimental)`, built from source
- GCC 15.2.0 (MinGW-w64)

Not tested on Linux.
