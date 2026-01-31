# Processes

From the repository root, run `make` and try these experiments.

```sh
./build/siblings
./build/dot_product 7
./build/fork_tree 3 0
04-processes/observe.sh
./build/shell
```

**One parent, two children.** [siblings.c](siblings.c) forks from the parent twice. The children have different PIDs and the same parent PID. The monotonic clock includes time spent asleep.

**A shared result file.** [dot_product.c](dot_product.c) generates two repeatable 120-element vectors. Each of 1–120 workers writes one partial sum at a distinct offset in an anonymous temporary file. The parent waits for every worker before summing. Compare 1, 7 and 32 workers to check uneven partitions.

**Process growth.** In [fork_tree.c](fork_tree.c), every process forks on every iteration. Three iterations produce eight processes including the original. Five produce 32, the maximum allowed here. The second argument sets the pause in seconds. [observe.sh](observe.sh) uses `pstree` to sample both runs while the children are alive.

**A minimal shell.** [shell.c](shell.c) splits commands on whitespace and calls `execvp`. Try `bg sleep 2`, then `pwd`. Foreground commands wait for their own child. Background children are collected between commands and the shell waits for outstanding jobs on `exit` or EOF. Quoting, redirection and pipelines are outside this parser.
