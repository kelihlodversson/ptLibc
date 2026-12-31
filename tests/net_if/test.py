#!/usr/bin/env python3
"""Check interface lookup with the native GEMDOS command boundary modeled."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    (work / "net").mkdir()
    (work / "net/if.h").symlink_to(root / "include/net/if.h")
    (work / "mint").mkdir()
    (work / "mint/mintbind.h").write_text(
        "long Fcntl(int32_t, long, unsigned short);\n"
    )
    program = work / "net-if-test"
    subprocess.run(
        [*shlex.split(os.getenv("HOSTCC", "cc")), "-std=c11", "-D_POSIX_C_SOURCE=200809L",
         "-Wall", "-Wextra", "-Werror", "-include", "stdint.h", "-D__ptos_fd_t=int32_t",
         "-Dsocket=mock_socket", "-Dclose=mock_close", "-I", work,
         root / "sources/net_if.c", root / "tests/net_if/test.c", "-o", program],
        check=True,
    )
    subprocess.run([program], check=True)
