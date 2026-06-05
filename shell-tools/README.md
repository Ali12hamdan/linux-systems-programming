# Shell tools

Run from the repository root with Bash and GNU core utilities.

```sh
shell-tools/compilers.sh
shell-tools/history.sh
DELAY=0 shell-tools/snapshot.sh
make hello && ./build/hello
```

- [Compiler names](compilers.sh) filters `/usr/bin` for names containing `gcc`, sorts in reverse byte order and keeps the last five. Redirect stdout to save the list.
- [History](history.sh) records only the commands run inside the script. It leaves the calling shell's history alone.
- [Snapshots](snapshot.sh) writes oldest-first listings of `/` and `$HOME` into separate folders under a fresh temporary directory. The script prints the location and leaves the files there for inspection. Omit `DELAY=0` for a three-second pause before each creation. Listings can contain private filenames.
- [Hello world](hello.c) is the smallest example of the C build.
