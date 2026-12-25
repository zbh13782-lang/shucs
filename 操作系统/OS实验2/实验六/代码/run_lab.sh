#!/bin/sh
set -eu
export LC_ALL=C
src=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"

ls -l /dev
ls /dev | wc > data.out
cat data.out
stat -c %A /dev/* | cut -c1 | sort | uniq -c
head -c 4 /dev/null | wc -c
head -c 4 /dev/zero | od -An -tx1

gcc -std=c17 -Wall -Wextra -Werror -pedantic "$src/device.c" -o device
./device /dev/null /dev/zero /dev/tty /dev/ptmx /dev/pts/ptmx data.out
if mknod sample-block b 7 0; then
    ls -l sample-block
    ./device sample-block
fi

stat -c "%n dev=%Hd,%Ld rdev=%Hr,%Lr" /dev/null /dev/zero /dev/tty
ls -l /dev/ptmx /dev/pts/ptmx
if [ -c /dev/console ]; then
    ./device /dev/console
fi
./device missing /dev/null || test "$?" -eq 1
./device || test "$?" -eq 2
