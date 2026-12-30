#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Bootstrap native TableGen, cross-build LLVM and link native EDOS tools."""
from pathlib import Path
import os
import subprocess as sp
import sys
from driver import link

root = Path(__file__).resolve().parent
stage, work, os_build, ninja, jobs = sys.argv[1:]
work, os_build = Path(work).resolve(), Path(os_build).resolve()
os.environ["PATH"] = str(Path(ninja).parent) + os.pathsep + os.environ["PATH"]
os.environ["EDOS_INCLUDE"] = str(os_build / "musl-libc/edos/include")
os.environ["EDOS_CXX"] = str(work / "cxx")
source = root / "upstream/llvm"
guest = work / "guest"
runtime = work / "runtime"
native = work / "host/bin"
common = ["-DCMAKE_BUILD_TYPE=Release", "-DLLVM_TARGETS_TO_BUILD=X86"]
common += ["-DLLVM_" + feature + "=OFF" for feature in
           "INCLUDE_TESTS INCLUDE_EXAMPLES INCLUDE_BENCHMARKS ENABLE_ZSTD ENABLE_ZLIB ENABLE_LIBXML2 ENABLE_ASSERTIONS".split()]
cross = "-DCMAKE_TOOLCHAIN_FILE=" + str(root / "cmake/guest.cmake")
opt = "-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG"
tablegen = "-DLLVM_TABLEGEN=" + str(native / "llvm-tblgen")


def configure(src, dst, *options):
    sp.check_call(["cmake", "-S", src, "-B", dst, "-G", "Ninja", *options])


def build(dst, *targets):
    sp.check_call([ninja, "-C", dst, "-j", jobs, *targets])


def inputs(tool):
    # The upstream CMake target supplies its transitive library closure.
    # Use only the COFF objects and archives, bypassing the Unix link rule.
    graph = sp.check_output([ninja, "-C", guest, "-t", "query", "bin/" + tool], text=True)
    files = [line.strip().removeprefix("| ") for line in graph.splitlines()]
    objects = sorted({f for f in files if f.startswith("tools/") and f.endswith(".o")})
    libs = sorted({f for f in files if f.startswith("lib/") and f.endswith(".a")})
    if not objects or not libs:
        raise RuntimeError("Missing LLVM link inputs for " + tool)
    return objects + libs


if stage == "guest":
    if not (os_build / "libefi64dos_musl.a").exists():
        sys.exit("Build efi64dos_musl first or set LLVM_OS_BUILD")
    configure(source, work / "host", *common, opt, "-DLLVM_ENABLE_THREADS=OFF")
    build(work / "host", "llvm-tblgen", "llvm-min-tblgen")
    sp.check_call(["cmake", "-DOUT=" + str(work / "cxx"), "-P", root / "cmake/headers.cmake"])
    configure(root / "runtime", runtime, cross,
              "-DEDOS_SYSCALLS=" + str(root.parent / "musl-libc/runtime/syscalls.c"))
    build(runtime)
    # Cross try_compile uses static libraries, so unavailable functions
    # declared in POSIX headers cannot be discovered with link probes.
    missing = """REGISTER_FRAME DEREGISTER_FRAME UNW_ADD_DYNAMIC_FDE FUTIMENS FUTIMES
                 GETRUSAGE POSIX_SPAWN PREAD SIGALTSTACK STRERROR_R _UNWIND_BACKTRACE GETAUXVAL"""
    disabled = "THREADS PIC BACKTRACES LZMA LIBEDIT LIBPFM FFI WARNINGS PER_TARGET_RUNTIME_DIR"
    configure(source, guest, *common, cross, tablegen,
              "-DCMAKE_PROJECT_LLVM_INCLUDE=" + str(root / "cmake/port.cmake"),
              "-DCMAKE_CXX_FLAGS_RELEASE=-Os -DNDEBUG -w -DLLVM_DISABLE_ABI_BREAKING_CHECKS_ENFORCING=1",
              "-DCMAKE_SKIP_RPATH=ON", "-DLLVM_DISABLE_ASSEMBLY_FILES=ON",
              "-DLLVM_HOST_TRIPLE=x86_64-w64-windows-gnu",
              "-DLLVM_NATIVE_TOOL_DIR=" + str(native),
              *["-DHAVE_" + k + "=OFF" for k in missing.split()],
              *["-DLLVM_ENABLE_" + k + "=OFF" for k in disabled.split()])
    tools = (root / "tools.txt").read_text().split()
    dependencies = {tool: inputs(tool) for tool in tools}
    build(guest, *sorted(set().union(*dependencies.values())))
    (work / "bin").mkdir(exist_ok=True)
    (work / "os-build.txt").write_text(str(os_build))
    for tool, files in dependencies.items():
        link(work, work / "bin" / (tool + ".exe"), [guest / f for f in files])
elif stage == "host":
    configure(source, work / "clang", *common, opt, tablegen, "-DLLVM_ENABLE_PROJECTS=clang",
              "-DLLVM_DEFAULT_TARGET_TRIPLE=x86_64-w64-windows-gnu")
    build(work / "clang", "clang", "clang-resource-headers")
