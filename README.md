# Linux systems programming

A single-CPU scheduler, a two-process virtual memory simulator and a persistent 128 KiB filesystem anchor this collection of C and Bash programs. Smaller examples isolate the mechanisms they use, from `fork` and signals to shared mappings and inode tables.

## Run the examples

Use Linux with a C17 compiler, GNU Make, Bash and standard GNU utilities. The tests also need Python 3. Run these commands from the repository root.

```sh
make
make demo
make test
```

The [walkthrough](scripts/demo.sh) counts primes two ways, compares three schedules, evicts a dirty page and reopens a saved filesystem image. It runs without sudo and cleans up its temporary image.

Build one program with a target such as `make scheduler`. Executables go in `build/`. The command `make clean` removes that directory, including any sample files saved there.

## One workload, three schedules

[Seven jobs](06-scheduling/data.txt) arrive at different times and need 30 ticks of CPU time. Each digit below is the ID of the running job for one tick. Dots mark the two idle ticks before the first arrival.

```text
Tick           0         10        20        30
               |         |         |         |
First come     ..444433333333500111111666666222
Shortest job   ..444450011111166666622233333333
Round robin    ..443354400331166331166332211662
```

Shortest job first gives the lowest **mean waiting time** at 4.86 ticks, but job 3 waits 21 ticks to start. Round robin gives that job a turn after just one tick and achieves the lowest **mean response time** at 3.43 ticks.

```sh
./build/scheduler rr 06-scheduling/data.txt 2
```

Change the final argument to vary the time slice. Add `--tick-ms 50` to watch the scheduler suspend and resume real worker processes.

## Project guide

| | Project | What to try |
|---|---|---|
| 01 | [Shell tools](01-shell/) | Filter compiler names and capture time-ordered directory snapshots. |
| 02 | [C basics](02-c-basics/) | Reverse text, convert between bases and count character frequencies. |
| 03 | [Data structures](03-data-structures/) | Traverse a directory tree and reduce typed arrays with function pointers. |
| 04 | [Processes](04-processes/) | Observe a fork tree, split a dot product across workers and run a small shell. |
| 05 | [IPC and threads](05-ipc-threads/) | Broadcast through FIFOs and compare static partitioning with mutex-protected work sharing. |
| 06 | [Scheduling](06-scheduling/) | Replay the CPU trace above or control a running agent with signals. |
| 07 | [Memory allocation](07-memory/) | See how a single placement changes fragmentation and process a file in mapped chunks. |
| 08 | [Virtual memory](08-virtual-memory/) | Follow a page fault between the MMU and pager and measure resident memory. |
| 09 | [Page replacement](09-page-replacement/) | Compare random, NFU and aging policies and distinguish TLB misses from page faults. |
| 10 | [File events](10-file-events/) | Watch hard links, symbolic links and metadata changes with `inotify`. |
| 11 | [Filesystems](11-filesystems/) | Reopen a block image, inspect an ext4 root and optionally run a `chroot` demo. |

Each directory includes commands, inputs and notes on interpreting the output. The [test suite](tests/) checks observable behavior, including child lifecycles, page writebacks, invalid input and data persistence. The [Linux workflow](.github/workflows/ci.yml) builds with warnings as errors and runs the tests and walkthrough.
