# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.25)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(Efi64DosLLVM NONE)
    include(../system/cmake/Dependencies.cmake)
    set(default_os "${CMAKE_CURRENT_SOURCE_DIR}/../cmake-build-debug")
else()
    set(default_os "${CMAKE_BINARY_DIR}")
endif()
prepare_source(llvm llvm/llvm-project 339a40007ac7dbe020fda83d47cda38aa576b061 llvm/CMakeLists.txt)
set(LLVM_OS_BUILD "${default_os}" CACHE PATH "EFI64-DOS musl build")
set(LLVM_PORT_JOBS 4 CACHE STRING "Parallel jobs for LLVM")
find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
get_filename_component(ninja_dir "${CMAKE_MAKE_PROGRAM}" DIRECTORY)
find_program(EDOS_NINJA ninja HINTS "${ninja_dir}" REQUIRED)
foreach(stage guest host)
    add_custom_target(llvm-${stage}
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/build.py"
          ${stage} "${CMAKE_CURRENT_BINARY_DIR}" "${LLVM_OS_BUILD}" "${EDOS_NINJA}" "${LLVM_PORT_JOBS}"
        USES_TERMINAL VERBATIM)
endforeach()
if(TARGET efi64dos_musl)
    add_dependencies(llvm-guest efi64dos_musl)
endif()
add_dependencies(llvm-host llvm-guest)

# Stage independently of installer images and regular SDK installs.
set(port "${CMAKE_CURRENT_BINARY_DIR}")
set(upstream "${CMAKE_CURRENT_SOURCE_DIR}/upstream")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS tools.txt)
file(STRINGS tools.txt programs)
foreach(program IN LISTS programs)
    install(FILES "${port}/bin/${program}.exe" DESTINATION bin COMPONENT llvm-tools EXCLUDE_FROM_ALL)
endforeach()
install(CODE "file(GLOB archives \"${port}/guest/lib/libLLVM*.a\")
    file(INSTALL DESTINATION \"\${CMAKE_INSTALL_PREFIX}/usr/lib64\" TYPE FILE FILES \${archives})"
    COMPONENT llvm-devel EXCLUDE_FROM_ALL)
install(FILES "${port}/runtime/libedoscxx.a" "${port}/runtime/libedosbuiltins.a"
              "${port}/runtime/libedosposix.a" "${port}/runtime/CMakeFiles/start.dir/init.c.o"
        DESTINATION usr/lib64 COMPONENT llvm-devel EXCLUDE_FROM_ALL)
foreach(tree llvm llvm-c)
    install(DIRECTORY "${upstream}/llvm/include/${tree}" "${port}/guest/include/${tree}"
            DESTINATION usr/include COMPONENT llvm-devel EXCLUDE_FROM_ALL OPTIONAL
            FILES_MATCHING PATTERN "*.h" PATTERN "*.def" PATTERN "*.inc" PATTERN "*.gen"
            PATTERN "CMakeFiles" EXCLUDE)
endforeach()
install(DIRECTORY "${upstream}/libcxx/include/" "${port}/cxx/"
        DESTINATION usr/include/c++/v1 COMPONENT llvm-devel EXCLUDE_FROM_ALL
        PATTERN "*.in" EXCLUDE PATTERN "CMakeLists.txt" EXCLUDE)
foreach(component llvm-tools llvm-devel)
    foreach(part llvm libcxx compiler-rt libc)
        install(FILES "${upstream}/${part}/LICENSE.TXT" DESTINATION usr/share/licenses/llvm
                RENAME "${part}.txt" COMPONENT ${component} EXCLUDE_FROM_ALL)
    endforeach()
    install(FILES LICENSE ../musl-libc/COPYRIGHT DESTINATION usr/share/licenses/llvm
            COMPONENT ${component} EXCLUDE_FROM_ALL)
endforeach()

set(cc "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/driver.py" --work "${port}")
set(samples "${CMAKE_CURRENT_SOURCE_DIR}/examples")
add_custom_target(llvm-examples
    COMMAND ${cc} -Os --with-llvm "${samples}/codegen.c" -o "${port}/bin/codegen.exe"
    COMMAND ${cc} -c "${samples}/answer.ll" -o "${port}/answer.obj"
    COMMAND ${cc} -Os -std=c++20 "${samples}/hello.cpp" "${port}/answer.obj" -o "${port}/bin/llhello.exe"
    DEPENDS llvm-host VERBATIM USES_TERMINAL)
