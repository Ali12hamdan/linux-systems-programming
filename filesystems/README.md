# Filesystems and process roots

## A persistent 128 KiB filesystem

Run `make` from the repository root. Start with a new image path for the first command. The second invocation reopens the same image.

```sh
./build/tinyfs build/demo.img < filesystems/commands.txt
printf 'L\nR notes 1\n' | ./build/tinyfs build/demo.img
```

```text
notes 2 blocks
notes[1] = still here after restart
```

[The simulator](tinyfs.c) stores a flat directory of up to 16 files. Each fixed-size file has at most eight direct pointers. A logical block number is zero-based within its file. The physical block it refers to is always between 1 and 127.

![TinyFS metadata and direct block pointers after the example batch](layout.svg)

The two `notes` blocks are numbered 0 and 1 within the file. The inode maps them to **physical blocks 1 and 2**. Deleting `scratch` frees physical block 3 for reuse. The allocation map still reserves block 0 for metadata.

| Command | Effect |
|---|---|
| `C notes 2` | Allocate two zeroed blocks for a unique name of 1–16 bytes |
| `W notes 1 hello world` | Replace the second block with up to 1,023 bytes of text |
| `R notes 1` | Read the second block |
| `L` | List names and sizes in blocks |
| `D notes` | Release the inode and data blocks |

Use whitespace-free names without slashes. If no image path is supplied on the command line, the first input line supplies it. The [example batch](commands.txt) creates two files and deletes one. Commands run in memory until EOF. A rejected command cancels the batch before anything is saved. The image uses native byte order and supports one writer at a time. Saving rewrites the image in place and provides no crash recovery.

## The same program with two different roots

`filesystems/root_demo.sh` creates a temporary 50 MiB ext4 image and inspects its root with `debugfs`. It also runs [list_root.c](list_root.c) on the host. This path needs `mkfs.ext4` and `debugfs` from e2fsprogs, plus `ldd` and `mountpoint`. It runs without sudo.

[The script](root_demo.sh) has an optional `--mount` mode for a disposable Linux environment with loop devices and sudo. It mounts the new image read-only, runs the listing program under `chroot`, then unmounts and cleans up. The [original output](original-roots.txt) shows the difference. Inside the image, `/` contained only the staged files, libraries, tools and filesystem entries. Outside it, the same program saw the host directory tree. The staged tools now live under `/bin`.
