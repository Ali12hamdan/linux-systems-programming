# Allocation and mapped files

## How placement changes fragmentation

Run `make` at the repository root, then compare these two runs.

```sh
./build/allocator memory-allocation/queries.txt 24
./build/allocator memory-allocation/queries.txt
```

The [query file](queries.txt) contains `allocate ID SIZE` and `clear ID` operations followed by `end`. A nonzero ID labels occupied cells. The [allocator](allocator.c) resets memory and replays the same queries for each policy.

After the two clears in the 24-cell run, the free regions have lengths 6, 4 and 10. The next request needs three cells.

| Policy | Offset chosen for ID 5 | Can ID 6 still fit nine cells? |
|---|---:|---|
| First fit | 0 | Yes |
| Best fit | 8 | Yes |
| Worst fit | 14 | No |

Worst fit splits the only region long enough to satisfy the last request. The **total** free space is identical after ID 5 in all three runs. Only the placement differs.

Omit the size for ten million cells. The program measures queries per CPU second without counting parsing, memory resets or printing. Tiny runs may fall below clock resolution. Offset `-1` marks a failed allocation.

## Change a file one mapping at a time

```sh
./build/mmap_text build/sample.txt 5
wc -c build/sample.txt
```

[mmap_text.c](mmap_text.c) creates a new file from printable random bytes, with a newline after every 1,024 characters. It maps up to 1,024 system pages at a time, counts uppercase letters and replaces them in place. The example creates 5 MiB (5,242,880 bytes) to exercise a short final mapping on a system with 4 KiB pages. The default is 1 MiB and the maximum is 500 MiB. Choose a fresh path for each run.
