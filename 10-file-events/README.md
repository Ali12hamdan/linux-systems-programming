# File events, links and permissions

Run `make` then `10-file-events/demo.sh` from the repository root. The [demo](demo.sh) creates a temporary workspace, starts the [inotify monitor](monitor.c), waits for its watch to be active and runs the [link operations](links.c). It prints the event log and removes its workspace on exit.

## What the watch sees

1. Three names initially identify the same device and inode. Moving one name to the parent directory keeps the link count at three.
2. Writing through `myfile11.txt` produces a `modify` event for that name. Changing the moved file outside the watched directory does not produce a `modify` event for the symlink `myfile13.txt`. The symlink itself has its own inode.
3. Removing `myfile12.txt` leaves two hard links, one inside the watched directory and one outside it.

To watch a directory directly, run `./build/monitor PATH`. The watch covers the directory and its immediate entries. Press Ctrl+C for a final snapshot. Metadata is sampled when the program handles an event. A name already moved or deleted may be gone by then.

## Inspect metadata

`10-file-events/metadata.sh` runs [five small experiments](metadata.sh) in a private temporary directory. They compare file encodings and executables, copies and inode numbers, hard links and search scope, dangling symlinks, and permission changes. The last three modes show how to read octal permissions.

| Mode | Owner | Group | Others |
|---|---|---|---|
| 660 | rw- | rw- | --- |
| 775 | rwx | rwx | r-x |
| 777 | rwx | rwx | rwx |
