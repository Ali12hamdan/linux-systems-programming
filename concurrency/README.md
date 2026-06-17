# Pipes and POSIX threads

Run `make` from the repository root first.

```sh
printf 'hello\n' | ./build/channel
printf 'alpha\nbeta\n' | concurrency/broadcast.sh 3
./build/greetings 3
./build/primes_static 10000 4
./build/primes_mutex 10000 4
```

[Channel](channel.c) passes a short message through an anonymous pipe to a child process. A read consumes bytes, so multiple readers on one FIFO would compete for messages. [Broadcast](broadcast.sh) starts one [subscriber](subscriber.c) per FIFO and the [publisher](publisher.c) writes every line to each one. The order across subscribers varies. Each sees `alpha` before `beta`. Input ends at EOF. Use one to three readers and up to 1,024 bytes per line.

[Greetings](greetings.c) joins each thread before starting the next. In contrast, the prime counters start all workers before joining any of them.

## Counting primes below ten million

[Static partitioning](primes_static.c) divides the range into disjoint intervals and sums private counts. The [mutex version](primes_mutex.c) claims one candidate at a time under a lock, tests it outside the lock and locks again to record a prime.

```mermaid
flowchart TB
    A["Candidates from 0 to N − 1"] --> S["Static intervals"]
    A --> M["Mutex-protected counter"]
    S --> B["Count a private interval"]
    B --> C["Join workers and sum counts"]
    M --> D["Claim one candidate under lock"]
    D --> E["Test outside the lock"]
    E --> F["If prime, increment under lock"]
    F -->|More work| D
    F -->|Done| G["Join workers and read total"]
```

![Median time and range for static versus mutex work sharing at five thread counts](results/prime-times.svg)

| Threads | Static median (s) | Mutex median (s) |
|---:|---:|---:|
| 1 | 2.445 | 2.526 |
| 2 | 1.579 | 1.372 |
| 4 | 1.091 | 1.088 |
| 10 | 0.641 | 1.645 |
| 100 | 0.541 | 1.624 |

At two threads, dynamic work sharing finished sooner. At four, the two ranges overlap. At ten, the mutex version took about 2.6 times as long. Every candidate requires a lock in that version. Static workers spend no time competing for a shared counter.

### Reproduce the comparison

```sh
make benchmark
make benchmark LIMIT=100000 RUNS=2
```

The first command runs five rounds on ten million candidates. The second is a quick check. Each run writes `build/primes.csv` and `build/prime-times.svg`. The [runner](benchmark.py) shuffles the ten configurations with a fixed seed in each round and measures wall time from process launch through exit, including thread startup and joins.

All 50 [recorded runs](results/primes.csv) returned **664,579** primes. The host ran x86-64 Linux, GCC 13.3 with `-O2` and 12 available logical CPUs. Expect timings to vary with CPU and load. An [earlier static run](original-static-timings.txt) even showed a small slowdown from ten to 100 threads.

To redraw the published chart without timing anything, run `python3 concurrency/chart.py concurrency/results/primes.csv build/prime-times.svg` after `make`.
