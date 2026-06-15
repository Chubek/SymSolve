cmake_minimum_required(VERSION 3.16)
project(SymSolve VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)

option(SYMSOLVE_BUILD_TESTS "Build tests" ON)
option(SYMSOLVE_INSTALL_DOCS "Install docs" ON)
option(SYMSOLVE_INSTALL_SYNTAX "Install syntax file" ON)
option(SYMSOLVE_BUILD_EXAMPLES "Build examples" ON)
option(SYMSOLVE_INSTALL_STDPLUGIN "Install built-in stdplugin headers" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SYMSOLVE_EXTRA_INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Simdette/include")
  list(APPEND SYMSOLVE_EXTRA_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/Simdette/include")
endif()

add_executable(symsolve-cli symsolve-cli.cpp)
target_include_directories(symsolve-cli PRIVATE ${SYMSOLVE_EXTRA_INCLUDE_DIRS})

install(TARGETS symsolve-cli RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES
  ${CMAKE_CURRENT_SOURCE_DIR}/SymSolve.hpp
  ${CMAKE_CURRENT_SOURCE_DIR}/SymSolve-Plugin.hpp
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

if(SYMSOLVE_INSTALL_STDPLUGIN)
  install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/stdplugin/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/stdplugin
    FILES_MATCHING PATTERN "*.hpp")
endif()

if(SYMSOLVE_INSTALL_SYNTAX)
  install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/symsolve.syntax DESTINATION ${CMAKE_INSTALL_DATADIR}/symsolve)
endif()

if(SYMSOLVE_INSTALL_DOCS)
  install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/docs/ DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/symsolve)
endif()

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/cmake/symsolve.pc.in ${CMAKE_CURRENT_BINARY_DIR}/symsolve.pc @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/symsolve.pc DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)

if(SYMSOLVE_BUILD_TESTS)
  enable_testing()
  add_executable(symsolve-tests tests/test_symsolve.cpp)
  target_include_directories(symsolve-tests PRIVATE ${SYMSOLVE_EXTRA_INCLUDE_DIRS})
  add_test(NAME symsolve-tests COMMAND symsolve-tests)
endif()

if(SYMSOLVE_BUILD_EXAMPLES)
  add_executable(symsolve-example-basic examples/basic_parse.cpp)
  add_executable(symsolve-example-dsl examples/dsl_usage.cpp)
  add_executable(symsolve-example-appleseed examples/appleseed_demo.cpp)
  target_include_directories(symsolve-example-basic PRIVATE ${SYMSOLVE_EXTRA_INCLUDE_DIRS})
  target_include_directories(symsolve-example-dsl PRIVATE ${SYMSOLVE_EXTRA_INCLUDE_DIRS})
  target_include_directories(symsolve-example-appleseed PRIVATE ${SYMSOLVE_EXTRA_INCLUDE_DIRS})
  install(TARGETS symsolve-example-basic symsolve-example-dsl symsolve-example-appleseed
    RUNTIME DESTINATION ${CMAKE_INSTALL_DATADIR}/symsolve/examples/bin)
  install(FILES
    examples/basic_parse.cpp
    examples/dsl_usage.cpp
    examples/appleseed_demo.cpp
    DESTINATION ${CMAKE_INSTALL_DATADIR}/symsolve/examples)
endif()
