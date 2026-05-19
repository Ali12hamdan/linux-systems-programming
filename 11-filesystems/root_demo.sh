#!/usr/bin/env bash
set -euo pipefail

if [[ $# -gt 1 || ( -n ${1:-} && ${1:-} != --mount ) ]]; then
    echo "Usage: $0 [--mount]" >&2
    exit 1
fi
root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
tree="$work/tree"
image="$work/lofs.img"
disk="$work/mount"
cleanup() {
    # Never remove the workspace if a mounted image cannot be detached.
    if mountpoint -q "$disk"; then
        sudo umount "$disk" || { echo "Still mounted at $disk" >&2; return 1; }
    fi
    rm -rf -- "$work"
}
trap cleanup EXIT
trap 'exit 130' INT TERM
mkdir -p "$tree/bin" "$disk"
printf 'Ali\n' > "$tree/file1"
printf 'Hamdan\n' > "$tree/file2"

# Include the runtime loader as well as libraries resolved by ldd.
get_libs() {
    ldd "$1" | awk '$2 == "=>" && $3 ~ /^\// {print $3} $1 ~ /^\// {print $1}'
}
for name in bash cat echo ls list_root; do
    if [[ $name == list_root ]]; then
        binary="$root/build/list_root"
    else
        binary=$(type -P "$name")
    fi
    cp "$binary" "$tree/bin/$name"
    libs=$(get_libs "$binary")
    while IFS= read -r lib; do
        if [[ -n $lib ]]; then cp -L --parents "$lib" "$tree"; fi
    done <<< "$libs"
done

# Format a new image from the staged tree without attaching a device.
truncate -s 50M "$image"
mkfs.ext4 -q -d "$tree" "$image"
echo 'Image root'
debugfs -R 'ls -p /' "$image"
if [[ ${1:-} == --mount ]]; then
    # Request a loop device for this image only. Unmounting releases it.
    sudo mount -o loop,ro,nosuid,nodev "$image" "$disk"
    echo 'Inside chroot'
    sudo chroot "$disk" /bin/list_root
fi
echo 'Host root'
"$root/build/list_root"
