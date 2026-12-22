cmake_minimum_required(VERSION 3.16)
project(owlscript LANGUAGES CXX)

# Enforce C++17 across all targets
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Default to Release (-O2/-O3) if no build type is specified
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Define the executable and its source files
add_executable(owlscript
    src/owlscript.cpp
    src/lex/lexer.cpp
    src/parse/actions.cpp
    src/parse/ast.cpp
    src/parse/parser.cpp
    src/compile/bcgen.cpp
    src/compile/compile_expr.cpp
    src/compile/compile_stmt.cpp
    src/compile/compile_load_store.cpp
    src/compile/scopingst.cpp
    src/util/stringhash.cpp
    src/vm/alloc.cpp
    src/vm/callframe.cpp
    src/vm/closure.cpp
    src/vm/constpool.cpp
    src/vm/gc.cpp
    src/vm/heapitem.cpp
    src/vm/ds/IndexedList.cpp
    src/vm/ds/hashtable.cpp
    src/vm/primitives.cpp
    src/vm/stackitem.cpp
    src/vm/vm.cpp
    src/vm/regex/regex.cpp
)

# Apply AddressSanitizer and debug symbols only when building in Debug mode
target_compile_options(owlscript PRIVATE
    $<$<CONFIG:Debug>:-fsanitize=address -g>
    $<$<CONFIG:Release>:-O2>
)

target_link_options(owlscript PRIVATE
    $<$<CONFIG:Debug>:-fsanitize=address>
)

# Install to /usr/local/bin by default (standard CMAKE_INSTALL_PREFIX on Unix)
install(TARGETS owlscript DESTINATION bin)