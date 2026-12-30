#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Clang driver for static x86-64 EDOS executables and LLVM objects."""
import argparse
import os
from pathlib import Path
import shlex
import subprocess as sp
import sys
import tempfile

# Apple Command Line Tools inject host headers when launching Python.
for key in ("CPATH", "C_INCLUDE_PATH", "CPLUS_INCLUDE_PATH"):
    os.environ.pop(key, None)

root = Path(__file__).resolve().parent
sys.path.insert(0, str(root.parent / "gnu/gcc/guest"))
from pack import pack_edos


def link(work, output, inputs):
    rt = work / "runtime"
    os_build = Path((work / "os-build.txt").read_text())
    start = rt / "CMakeFiles/start.dir"
    with tempfile.TemporaryDirectory() as temp:
        pe = Path(temp) / "image.pe"
        sp.check_call(["lld-link", "/lldmingw", "/entry:_start", "/nodefaultlib",
                       "/subsystem:console", "/opt:ref", "/out:" + str(pe),
                       start / "init.c.o", *start.rglob("syscalls.c.o"), *inputs,
                       rt / "libedoscxx.a", rt / "libedosbuiltins.a", rt / "libedosposix.a",
                       os_build / "libefi64dos_musl.a"])
        output.write_bytes(pack_edos(pe.read_bytes()))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--work", type=Path, default=root.parent / "build/llvm")
    parser.add_argument("--with-llvm", action="store_true", help="include guest LLVM headers and archives")
    parser.add_argument("-o", type=Path)
    args, rest = parser.parse_known_args()
    work = args.work.resolve()
    clang = os.getenv("EDOS_CLANG", str(work / "clang/bin/clang"))
    cxx = any(s.endswith((".cc", ".cpp", ".cxx", ".C")) for s in rest)
    key = "CMAKE_" + ("CXX" if cxx else "C") + "_FLAGS:STRING="
    cache = (work / "runtime/CMakeCache.txt").read_text().splitlines()
    flags = shlex.split(next(s[len(key):] for s in cache if s.startswith(key)))
    command = [clang, "--no-default-config", "--target=x86_64-w64-windows-gnu", *flags]
    guest = work / "guest"
    if args.with_llvm:
        command.extend(["-DLLVM_DISABLE_ABI_BREAKING_CHECKS_ENFORCING=1",
                        "-I", guest / "include", "-I", root / "upstream/llvm/include"])
    if any(s.endswith((".ll", ".bc", ".s")) for s in rest):
        command.append("-Wno-unused-command-line-argument")
    if any(s in rest for s in ("-c", "-E", "-S", "-fsyntax-only", "--version")):
        sp.check_call([*command, *rest, *(["-o", args.o] if args.o else [])])
        return
    sources, inputs, options = [], [], []
    for arg in rest:
        if not arg.startswith("-") and arg.endswith((".o", ".obj", ".a", ".lib")):
            inputs.append(arg)
        elif not arg.startswith("-") and arg.endswith((".c", ".cc", ".cpp", ".cxx", ".C", ".s", ".S", ".bc", ".ll")):
            sources.append(arg)
        else:
            options.append(arg)
    if not sources and not inputs:
        parser.error("supply source files, bitcode or COFF objects")
    with tempfile.TemporaryDirectory() as temp:
        for i, source in enumerate(sources):
            obj = Path(temp) / f"{i}.obj"
            sp.check_call([*command, *options, "-c", source, "-o", obj])
            inputs.append(obj)
        if args.with_llvm:
            inputs.extend(sorted((guest / "lib").glob("libLLVM*.a")))
        link(work, args.o or Path("a.exe"), inputs)


if __name__ == "__main__":
    main()
