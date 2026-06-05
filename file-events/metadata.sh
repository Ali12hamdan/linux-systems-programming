#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"

echo '1. File types and source encodings'
for dir in /dev /etc; do
    echo "$dir"
    find "$dir" -mindepth 1 -maxdepth 1 -printf '%y\n' | sort | uniq -c
done
cp "$root/shell-tools/hello.c" .
cc hello.c -o hello
file hello.c hello
sed -i 's/Hello world!/Привет, мир!/' hello.c
cc hello.c -o hello
file hello.c hello

echo '2. A copy has a different inode'
cp hello copy
stat -c '%n inode=%i blocks=%b block_bytes=%B size=%s mode=%a links=%h' hello copy
find /etc -maxdepth 1 -links 3 -printf '%n %p\n'

echo '3. Hard links share an inode'
mkdir local
for ((i=0; i<10; ++i)); do echo "$RANDOM"; done > local/numbers
ln local/numbers local/a
ln local/numbers local/b
ln local/numbers moved
cmp local/numbers local/a
ls -li local
du local/numbers
# Expanding the search by one directory also finds the moved link.
find local -samefile local/numbers
find . -samefile local/numbers

echo '4. A symlink can outlive its target'
ln -s "$work/target" alias
ls -li alias
mkdir target
ln -s "$work/target" alias/again
cp local/numbers alias/again/numbers
ls -li target/numbers alias/again/again/numbers
rm target/numbers target/again
rmdir target
[[ -L alias && ! -e alias ]] && echo 'Dangling link'

echo '5. Permission bits for owner, group and others'
touch permissions
for mode in a-w u=rwx,g=,o=rwx g=u 660 775 777; do
    chmod "$mode" permissions
    stat -c '%a %A' permissions
done
