# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.25)
project(EdosLlvmRuntime LANGUAGES C CXX)
set(root "${CMAKE_CURRENT_LIST_DIR}/../upstream")
set(CMAKE_CXX_STANDARD 23)
add_library(edoscxx STATIC abi.cpp)
target_compile_options(edoscxx PRIVATE -fsized-deallocation -Os -w)
target_compile_definitions(edoscxx PRIVATE _LIBCPP_BUILDING_LIBRARY _LIBCPP_HAS_CLOCK_GETTIME)
target_include_directories(edoscxx PRIVATE "${root}/libcxx/src" "${root}/libc")
foreach(file algorithm any atomic barrier bind call_once charconv chrono condition_variable
  condition_variable_destructor error_category exception expected functional future hash
  ios ios.instantiations iostream locale memory memory_resource mutex mutex_destructor
  new_handler new_helpers optional ostream random random_shuffle ryu/d2fixed ryu/d2s ryu/f2s
  shared_mutex stdexcept string system_error thread typeinfo valarray variant vector verbose_abort)
  target_sources(edoscxx PRIVATE "${root}/libcxx/src/${file}.cpp")
endforeach()
add_library(edosbuiltins STATIC)
foreach(file absvti2 addvti3 ashlti3 ashrti3 clzti2 cmpti2 ctzti2 divmodti4 divti3
  ffsti2 fixdfti fixsfti fixunsdfti fixunssfti floattidf floattisf floatuntidf floatuntisf
  int_util lshrti3 modti3 multi3 muloti4 mulvti3 negti2 negvti2 parityti2 popcountti2
  subvti3 ucmpti2 udivmodti4 udivti3 umodti3)
  target_sources(edosbuiltins PRIVATE "${root}/compiler-rt/lib/builtins/${file}.c")
endforeach()
target_compile_options(edosbuiltins PRIVATE -D__MINGW32__ -Os -w)
add_library(start OBJECT "${EDOS_SYSCALLS}" init.c)
target_compile_options(start PRIVATE -Os)
set(musl "${root}/../../musl-libc")
add_library(edosposix STATIC posix.c locale.c)
add_library(wide OBJECT "${musl}/upstream/src/stdlib/wcstol.c" "${musl}/upstream/src/stdlib/wcstod.c")
target_include_directories(wide PRIVATE "${musl}/internal" "$ENV{EDOS_INCLUDE}/../internal")
target_compile_options(wide PRIVATE -Os -include port.h)
target_sources(edosposix PRIVATE $<TARGET_OBJECTS:wide>)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/jump.obj"
    COMMAND clang --target=x86_64-w64-windows-gnu -c "${root}/../../tinycc/src/setjmp.S" -o jump.obj
    DEPENDS "${root}/../../tinycc/src/setjmp.S" VERBATIM)
target_sources(edosposix PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/jump.obj")
