# Virtual memory

Build with `make` and run these examples from the repository root.

## Shared pages

`./build/mapping` creates a [shared anonymous mapping](mapping.c) and forks. The child replaces a message, then the parent prints the same address after `waitpid`. The changed text is visible through the original mapping. The example uses only memory allocated by the program.

## A page fault between processes

```sh
./build/pager 4 2 random R0 R1 W1 R0 R2 W2 R0 R3 W2
```

The first two numbers set virtual pages and physical frames. `R0` reads page zero and `W1` writes page one. Each simulated page carries an eight-byte label. A write sets the dirty bit.

```mermaid
sequenceDiagram
    participant M as MMU (child)
    participant T as Shared page table
    participant P as Pager (parent)
    participant D as Simulated disk
    M->>T: Record the missing page
    M->>P: SIGUSR1
    P->>T: Read request and select a frame
    opt No free frame and victim dirty
        P->>D: Write victim back
    end
    D->>P: Load requested page
    P->>T: Invalidate victim and assign frame
    P->>M: SIGUSR2
    M->>T: Read the new mapping
    M->>T: Mark writes dirty and update counters
```

The [pager](pager.c) creates a temporary file and maps the [page table](../include/paging.h) before forking the [MMU](mmu.c). Both processes block the request and reply signals before starting. An early reply stays pending until the MMU waits for it. Hits require no signal. The pager reaps its child and reports disk reads and dirty evictions. See [replacement policies](../page-replacement/) to compare the same trace.

## Resident memory

`./build/rss` holds a new 10 MiB block each second for ten steps, touches its pages and reports peak resident memory with `getrusage`. [The program](rss.c) frees the blocks at the end. Use `./build/rss 2 0` for a short run.

In the original observation, peak RSS rose by roughly 10 MiB per step while the `si` and `so` columns of `vmstat 1` stayed near zero. Those columns measure system-wide swap traffic. The same allocation pattern can produce different swap activity under memory pressure.
