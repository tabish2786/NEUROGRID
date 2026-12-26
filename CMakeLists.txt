cmake_minimum_required(VERSION 3.20)
project(NEUROGRID VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(NEUROGRID_BUILD_TESTS "Build native test executable" ON)
option(NEUROGRID_BUILD_PYTHON "Build the pybind11 extension" OFF)
option(NEUROGRID_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(NEUROGRID_SANITIZERS "Enable AddressSanitizer and UBSan (GCC/Clang)" OFF)

function(neurogrid_enable_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive-)
    if(NEUROGRID_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    if(NEUROGRID_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  endif()
endfunction()

add_library(neurogrid_core
  src/network.cpp
  src/routing.cpp
  src/signals.cpp
  src/validator.cpp
  src/simulation.cpp)
add_library(NEUROGRID::core ALIAS neurogrid_core)
target_include_directories(neurogrid_core PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_compile_features(neurogrid_core PUBLIC cxx_std_20)
neurogrid_enable_warnings(neurogrid_core)
set_target_properties(neurogrid_core PROPERTIES POSITION_INDEPENDENT_CODE ON EXPORT_NAME core)

if(NEUROGRID_SANITIZERS AND NOT MSVC)
  target_compile_options(neurogrid_core PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
  target_link_options(neurogrid_core PUBLIC -fsanitize=address,undefined)
endif()

add_executable(neurogrid src/main.cpp)
target_link_libraries(neurogrid PRIVATE NEUROGRID::core)
neurogrid_enable_warnings(neurogrid)
target_compile_definitions(neurogrid PRIVATE
  NEUROGRID_COMPILER_ID="${CMAKE_CXX_COMPILER_ID}"
  NEUROGRID_COMPILER_VERSION="${CMAKE_CXX_COMPILER_VERSION}"
  NEUROGRID_BUILD_CONFIG="$<CONFIG>")
if(NEUROGRID_BUILD_TESTS)
  enable_testing()
  add_executable(neurogrid_tests tests/test_main.cpp)
  target_link_libraries(neurogrid_tests PRIVATE NEUROGRID::core)
  neurogrid_enable_warnings(neurogrid_tests)
  add_test(NAME neurogrid_tests COMMAND neurogrid_tests)
endif()

if(NEUROGRID_BUILD_PYTHON)
  find_package(Python REQUIRED COMPONENTS Interpreter Development.Module)
  set(PYBIND11_FINDPYTHON ON)
  find_package(pybind11 CONFIG REQUIRED)
  pybind11_add_module(_core MODULE python/src/bindings.cpp)
  target_link_libraries(_core PRIVATE NEUROGRID::core)
  neurogrid_enable_warnings(_core)
  if(MINGW)
    target_link_options(_core PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
  install(TARGETS _core LIBRARY DESTINATION neurogrid RUNTIME DESTINATION neurogrid)
endif()

include(GNUInstallDirs)
install(TARGETS neurogrid_core neurogrid EXPORT NeurogridTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT NeurogridTargets NAMESPACE NEUROGRID:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/NEUROGRID)
