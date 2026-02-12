# Pipes and POSIX threads

Run `make` from the repository root first.

```sh
printf 'hello\n' | ./build/channel
printf 'alpha\nbeta\n' | 05-ipc-threads/broadcast.sh 3
./build/greetings 3
./build/primes_static 10000 4
./build/primes_mutex 10000 4
```

[Channel](channel.c) passes a short message through an anonymous pipe to a child process. A read consumes bytes, so multiple readers on one FIFO would compete for messages. [Broadcast](broadcast.sh) starts one [subscriber](subscriber.c) per FIFO and the [publisher](publisher.c) writes every line to each one. The order across subscribers varies. Each sees `alpha` before `beta`. Input ends at EOF. Use one to three readers and up to 1,024 bytes per line.

[Greetings](greetings.c) joins each thread before starting the next. In contrast, the prime counters start all workers before joining any of them.

## Counting primes below ten million

[Static partitioning](primes_static.c) divides the range into disjoint intervals and sums private counts. The [mutex version](primes_mutex.c) claims one candidate at a time under a lock, tests it outside the lock and locks again to record a prime.

Run `05-ipc-threads/benchmark.sh` to repeat this comparison, or pass a smaller upper bound for a quick run. All ten runs below returned **664,579** primes. Times are elapsed seconds for one run per configuration on x86-64 Linux, GCC 13.3 with `-O2` and 12 available logical CPUs.

| Threads | Static | Mutex |
|---:|---:|---:|
| 1 | 2.253 | 2.368 |
| 2 | 1.473 | 1.295 |
| 4 | 1.107 | 1.035 |
| 10 | 0.647 | 1.577 |
| 100 | 0.523 | 1.640 |

The mutex version was slightly faster at two and four threads. At ten threads it took over twice as long as static partitioning. Dynamic assignment spreads expensive candidates across workers, but each candidate requires a lock. These timings depend on the machine and its load. The [earlier static run](original-static-timings.txt) even shows a small slowdown from ten to 100 threads.
