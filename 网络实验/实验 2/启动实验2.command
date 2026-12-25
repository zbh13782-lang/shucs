#!/bin/sh
set -eu
cd "$(dirname "$0")"
bundled="$HOME/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/bin/python3"
for python in "$bundled" /usr/bin/python3 python3; do
    if "$python" -c 'import tkinter' >/dev/null 2>&1; then
        exec "$python" -B app.py
    fi
done
printf '%s\n' '未找到支持 Tkinter 的 Python 3。请使用带 Tkinter 的 Python 运行 app.py。' >&2
exit 1
