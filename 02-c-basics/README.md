# C basics

Run `make` at the repository root. The examples below use ASCII text.

| Program | Try it | Result |
|---|---|---|
| [Numeric limits](limits.c) | `./build/limits` | Byte widths and maxima for five C types on this machine |
| [Reverse](reverse.c) | `./build/reverse <<< 'C language. More'` | `"egaugnal C"` |
| [Base conversion](convert.c) | `./build/convert 1234 8 2` | `1010011100` |
| [Frequency](frequency.c) | `./build/frequency 'Aa!'` | `a:2, a:2, !:1` |
| [Tribonacci](tribonacci.c) | `./build/tribonacci` | `T(4) = 4` and `T(36) = 1132436852` |

`reverse` stops at a period, newline or EOF. `frequency` reports a count at each position, including repeated letters. Both accept up to 256 bytes. `convert` accepts bases 2 through 10 and values up to `LLONG_MAX`. It checks each digit before accumulating the value and writes the result from right to left.
