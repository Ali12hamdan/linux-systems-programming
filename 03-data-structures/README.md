# Data structures and pointers

Build with `make` and run the commands from the repository root.

- `./build/cells` prints [three adjacent heap addresses](cells.c). Each step of the Tribonacci recurrence shifts the two newest terms and writes their three-term sum into the last cell.
- `./build/triangle` uses [three points](triangle.c) to calculate a distance and an area. The area is 14.25 square units.
- `./build/directory` builds an [in-memory tree](directory.c), appends to one file and walks the tree to print paths and byte counts. It never writes to the host's `/home` or `/bin`.
- `./build/aggregate` applies [function pointers](aggregate.c) to the same five integers and five doubles. The caller owns the initial seed and the final allocation. The fold frees intermediate results.
