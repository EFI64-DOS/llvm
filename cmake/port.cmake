# SPDX-License-Identifier: MIT
# Apply the EFI64-DOS file adapters only to build-tree copies. A Clang VFS
# overlay preserves relative includes and upstream paths in diagnostics.
function(edos_paths)
  set(src "${CMAKE_SOURCE_DIR}/lib/Support")
  set(dst "${CMAKE_BINARY_DIR}/edos/support")
  set(patch "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/edos.patch")
  find_program(PATCH_TOOL patch REQUIRED)
  file(MAKE_DIRECTORY "${dst}/Unix")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${patch}")
  set(files Path.cpp Unix/Path.inc FileUtilities.cpp)
  foreach(name IN LISTS files)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${src}/${name}")
    file(COPY_FILE "${src}/${name}" "${dst}/${name}")
    list(APPEND entries
      "{\"type\":\"file\",\"name\":\"${src}/${name}\",\"external-contents\":\"${dst}/${name}\"}")
  endforeach()
  execute_process(COMMAND "${PATCH_TOOL}" -p1 -i "${patch}" WORKING_DIRECTORY "${dst}"
                  COMMAND_ERROR_IS_FATAL ANY)
  list(JOIN entries "," roots)
  set(vfs "${CMAKE_BINARY_DIR}/edos/overlay.json")
  file(CONFIGURE OUTPUT "${vfs}" CONTENT [=[{"version":0,"use-external-names":false,"roots":[@roots@]}]=] @ONLY)
  foreach(unit Path.cpp FileUtilities.cpp)
    set_property(SOURCE "${src}/${unit}" DIRECTORY "${src}" APPEND PROPERTY COMPILE_OPTIONS -ivfsoverlay "${vfs}")
    set_property(SOURCE "${src}/${unit}" DIRECTORY "${src}" APPEND PROPERTY OBJECT_DEPENDS "${patch}" "${vfs}")
  endforeach()
endfunction()
cmake_language(DEFER CALL edos_paths)
