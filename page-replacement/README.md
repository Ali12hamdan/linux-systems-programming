# Page replacement and the TLB

Run `make` then `page-replacement/compare.sh` from the repository root. The [script](compare.sh) replays 12 requests against the same [two-process simulator](../virtual-memory/) with ten virtual pages, two frames and two translation lookaside buffer (TLB) entries.

![Hit, disk read or dirty eviction for each request in the trace](page-requests.svg)

Column headings are requests. A `W` in the heading marks a memory write. Inside the chart, `R+W` means the pager loaded a page and wrote back a dirty victim. For example, on the second `W2` the aging policy incurs two disk accesses while NFU hits RAM.

| Policy | Hits | Faults | Dirty evictions | Disk accesses |
|---|---:|---:|---:|---:|
| Random | 6 | 6 | 2 | 8 |
| Not frequently used (NFU) | 5 | 7 | 1 | 8 |
| Aging | 5 | 7 | 3 | 10 |

NFU and aging have the same hit ratio here. Aging evicts two more dirty pages, so it needs two additional disk writes. This is a result for one trace. Random uses a fixed seed, and its sequence can vary across C libraries.

[Replacement](replacement.c) selects only resident pages. NFU counts references since the last load. Aging shifts each resident page's eight-bit counter right on every access and sets the high bit for the referenced page. Both policies break ties by lowest page number.

Run `make paging-chart` to [redraw this trace](chart.py) with the local binaries. The result is `build/page-requests.svg`.

## A TLB miss can still hit RAM

```sh
./build/pager 5 2 aging --tlb R0 R1 R0
./build/pager 10 2 aging --tlb R0 R1 R0
```

The [TLB](tlb.c) keeps the most recently used translations, with one entry per five virtual pages rounded down and a minimum of one. In the first run, R1 displaces the translation for R0. All three lookups miss the TLB, yet the final R0 is still in RAM. The second run has two entries, so only two lookups miss. Eviction from RAM always invalidates the corresponding cached translation.
