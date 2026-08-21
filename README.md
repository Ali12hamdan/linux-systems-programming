# Linux systems programming

[![Linux checks](https://github.com/Ali12hamdan/linux-systems-programming/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ali12hamdan/linux-systems-programming/actions/workflows/ci.yml)
![C17](https://img.shields.io/badge/C-17-306998?logo=c&logoColor=white)
![Bash](https://img.shields.io/badge/GNU-Bash-197560?logo=gnubash&logoColor=white)
![Linux](https://img.shields.io/badge/Linux-POSIX-465574?logo=linux&logoColor=white)
[![MIT license](https://img.shields.io/badge/license-MIT-7254a3)](LICENSE)

Run a scheduler against live Linux processes, follow a page fault between two processes, reopen a 128 KiB filesystem and measure how threads share work. The programs use C17 and Bash, with Python for tests, benchmarks and charts.

![Terminal walkthrough of prime counting, scheduling, dirty page eviction and a filesystem restart](docs/demo.gif)

## Quick start

On Linux, use GCC, GNU Make, Bash, standard GNU utilities and Python 3. No third-party Python packages are required.

```sh
git clone https://github.com/Ali12hamdan/linux-systems-programming.git
cd linux-systems-programming
make
make demo
make test
```

The [walkthrough](scripts/demo.sh) runs without sudo and removes its temporary disk image. The [tests](tests/) cover process lifecycles, thread coordination, page writebacks and file persistence. Build a single program with a target such as `make scheduler`.

## CPU scheduling

[Seven jobs](scheduling/data.txt) compete for one core. Each colored slice shows the running job and how long it held the CPU.

[![First come, shortest job and round robin schedules over 32 ticks](scheduling/schedule.svg)](scheduling/)

Shortest job first minimizes mean waiting time on this workload at **4.86 ticks**, but P3 waits 21 ticks to start. Round robin gives P3 its first turn after one tick.

Open [scheduling/timeline.html](scheduling/timeline.html) locally to replay the trace, select a job and adjust the quantum. To see the same scheduling decisions applied to real worker processes, run the [scheduler](scheduling/) with a 50 ms tick.

```sh
./build/scheduler rr scheduling/data.txt 2 --tick-ms 50
```

## Virtual memory

The [MMU and pager](virtual-memory/) share a file-backed page table. On a fault, the MMU signals the pager and waits for a frame. A dirty victim needs a writeback before that frame can be reused.

[![Page hits, disk reads and dirty evictions across three replacement policies](page-replacement/page-requests.svg)](page-replacement/)

NFU and aging both hit RAM five times on this trace. Aging writes back three dirty pages versus one for NFU, bringing its total to **10 disk accesses instead of 8**. Run `./page-replacement/compare.sh` to inspect every request, or explore how [TLB misses differ from page faults](page-replacement/).

## TinyFS

[TinyFS](filesystems/) stores up to 16 files in a 128 KiB image. Each inode holds eight direct block pointers. The first block stores the entire allocation map and inode table.

[![The notes inode points to data blocks one and two in a TinyFS image](filesystems/layout.svg)](filesystems/)

Start with a fresh image path. The second process reads a block saved by the first.

```sh
./build/tinyfs build/notes.img < filesystems/commands.txt
printf 'L\nR notes 1\n' | ./build/tinyfs build/notes.img
```

## Concurrent computing

Two [POSIX thread implementations](concurrency/) count the primes below ten million. One partitions the range before launching workers. The other assigns one candidate at a time under a mutex.

[![Median wall time and observed range at one, two, four, ten and one hundred threads](concurrency/results/prime-times.svg)](concurrency/)

All [50 runs](concurrency/results/primes.csv) found **664,579 primes**. With two threads the mutex version finished sooner. With ten, static partitioning took 0.641 seconds versus 1.645 seconds for the mutex version. These measurements depend on the machine and its load.

```sh
make benchmark                         # Five rounds, ten million candidates
make benchmark LIMIT=100000 RUNS=2     # Quick check
```

## More programs

| Project | Try it |
|---|---|
| [Processes](processes/) | Observe a fork tree, divide a dot product across workers or launch a minimal shell. |
| [Memory allocation](memory-allocation/) | Compare first, best and worst fit on the same fragmented heap. |
| [File events](file-events/) | Watch hard links, symbolic links and metadata changes with `inotify`. |
| [Shell tools](shell-tools/) | Filter compiler names and capture time-ordered directory snapshots. |
| [C basics](c-basics/) | Reverse text, convert between bases and count character frequencies. |
| [Data structures](data-structures/) | Traverse a directory tree and reduce typed arrays with function pointers. |

<details>
<summary>Rebuild the charts and terminal recording</summary>

| Command | Generated files |
|---|---|
| `make timeline` | `build/timeline.html` and `build/schedule.svg` from the C scheduler |
| `make paging-chart` | `build/page-requests.svg` from the paging trace |
| `make benchmark` | `build/primes.csv` and `build/prime-times.svg` from new timed runs |
| `make demo-gif` | `build/demo.cast` and `build/demo.gif` from the walkthrough |

Only the GIF target needs [agg](https://github.com/asciinema/agg) and the DejaVu Sans Mono font. The recording uses paced playback for readability. `make clean` removes the entire `build/` directory, including local sample images.

</details>

## License

[MIT](LICENSE) © Ali Hamdan
