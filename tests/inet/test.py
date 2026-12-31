#!/usr/bin/env python3
"""Check the public BSD address layouts and hosted numeric conversions."""
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    for name in ("sys/socket.h", "netinet/in.h", "netinet/tcp.h", "arpa/inet.h"):
        header = work / name
        header.parent.mkdir(exist_ok=True)
        shutil.copyfile(root / "include" / name, header)

    cc = shlex.split(os.environ.get("HOSTCC", "cc")) + [
        "-std=c11", "-Wall", "-Wextra", "-Werror", "-D__ptos_fd_t=int32_t",
        "-I" + str(work),
    ]
    binary = work / "inet-test"
    subprocess.run(
        cc + [str(root / name) for name in (
            "tests/inet/layout.c", "tests/inet/test.c", "sources/inet.c",
        )] + ["-o", str(binary)],
        check=True,
    )
    subprocess.run([str(binary)], check=True)
