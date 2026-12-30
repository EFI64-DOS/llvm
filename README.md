# LLVM for EFI64-DOS

This port builds x86-64 EFI64-DOS applications and LLVM libraries on the host.
The guest runs the LLVM tools in `tools.txt`, including the IR optimizer
(`opt`), code generator (`llc`), assembler, bitcode linker and object utilities.
The host runs Clang and LLD. The examples exercise both sides.

## Build from the EFI64-DOS workspace

Use CMake, Ninja, Python 3.9+, Git, patch, a host C++ compiler, Clang with
the x86 backend, llvm-ar, llvm-ranlib and lld-link on PATH. The tested
bootstrap compiler was Homebrew LLVM 23 on Apple Silicon.

Keep this directory next to system, musl-libc, tinycc and gnu. The build
reuses the OS musl sysroot, TinyCC's x64 setjmp implementation and the GCC
port's EDOS packer. CMake fetches llvm/llvm-project at
`339a40007ac7dbe020fda83d47cda38aa576b061` into `llvm/upstream` if missing.
Existing checkouts are left in place. Use the pinned revision when rebuilding.
LLVM, Clang, libc++, libc headers and compiler-rt share that checkout.
The file adapter patch applies to build-directory copies through a Clang
virtual filesystem overlay.

```sh
cmake -S system -B cmake-build-debug -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/system/x86_64-efi-toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=Debug
cmake --build cmake-build-debug --target efi64dos_musl -j4
cmake -S llvm -B build/llvm -G Ninja -DLLVM_PORT_JOBS=4
cmake --build build/llvm --target llvm-guest
cmake --build build/llvm --target llvm-host
cmake --build build/llvm --target llvm-examples
```

For a combined build, add `-DBUILD_LLVM=ON` to the system configure command
and build those targets in `cmake-build-debug`. Pass
`--work cmake-build-debug/llvm` to the driver in that layout. The default
system build and installer do not include LLVM. Use a fresh LLVM build
directory if changing sysroots or compilers.

## Cross-compile on the host

```sh
llvm/driver.py -c llvm/examples/answer.ll -o build/llvm/answer.obj
llvm/driver.py -std=c++20 -Os llvm/examples/hello.cpp build/llvm/answer.obj -o build/llvm/bin/llhello.exe
llvm/driver.py --with-llvm -Os llvm/examples/codegen.c -o build/llvm/bin/codegen.exe
```

The driver reads the cross flags from the runtime build. It uses the
x86_64-w64-windows-gnu triple for COFF, LLP64 and the Microsoft x64 calling
convention, with EFI64-DOS defines and musl headers. Use the driver for the
final link. It runs lld-link without default libraries and converts the
static image into a relocatable EDOS executable with separate code and data.
The intermediate Windows triple does not bring in a Windows runtime.
Set `EDOS_CLANG` to use another compatible host Clang after building
`llvm-guest`. Supply library archives by file name. This driver handles
simple compile and link commands, with no general linker flag translation.

## Stage and run

```sh
cmake --install build/llvm --prefix "$PWD/build/llvm/stage" --component llvm-tools
cmake --install build/llvm --prefix "$PWD/build/llvm/stage" --component llvm-devel
```

The tools component installs 12 EDOS executables under `bin` (about 125 MiB).
The development component supplies static archives, constructor startup
object and headers under `usr/lib64` and `usr/include`. Use them alongside
the matching OS SDK. Neither component contains the host compiler.

For the QEMU check, use a disposable developer image with a 256 MiB EFS
partition. Include the executables in `build/llvm/bin` under `/bin` and copy
`examples/answer.ll` and `examples/check.sh` to the guest root. Run
`sh /check.sh`. Look for the C++ result 42, the symbol `generated` from
the LLVM C API, an AMD64 object, the archive member and the completion
message. The script uses `/tmp` for intermediate files.

## Scope

* Guest LLVM is static, single-threaded and x86-only. The Rust developer disk builds a native COFF linker and rustc using these archives. Native guest Clang is outside
  this port. `llvm-link` combines bitcode. `llc` emits assembly or objects.
* The C++ runtime is a subset of libc++ with integer compiler-rt builtins,
  a small allocation ABI and a C locale. Exceptions, RTTI, thread-safe
  static initialization, general wide formatting and dynamic plugins are
  unavailable. Optional compression and XML support are disabled.
* The POSIX adapter supports the file operations needed by the tools.
  Descriptor-based ownership changes, file shrinking, symlink creation,
  process resource limits, account lookup and alarm timeouts are limited
  or unavailable. File permissions are applied by path after close.
* Port sources are MIT licensed. Upstream code and the changes to LLVM
  sources in the patch follow the respective upstream licenses. See the
  LLVM project LICENSE.TXT files and musl COPYRIGHT. Both staging
  components include notices under `usr/share/licenses/llvm`.
