cmake_minimum_required(VERSION 4.5)
project(Snakelet VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

# 1. Build the library
file(GLOB MODULES CONFIGURE_DEPENDS src/*.cppm)
add_library(snakelet_lib)
target_sources(snakelet_lib PUBLIC FILE_SET CXX_MODULES FILES ${MODULES})
target_compile_features(snakelet_lib PUBLIC cxx_std_23)
target_compile_options(snakelet_lib PRIVATE -Wall -Wextra)

# 2. Build the CLI
add_executable(snakelet cli/main.cpp)
target_link_libraries(snakelet PRIVATE snakelet_lib)
target_compile_options(snakelet PRIVATE -Wall -Wextra)

# warnings are errors, except when snakelet is part of another project
set_target_properties(snakelet_lib snakelet PROPERTIES COMPILE_WARNING_AS_ERROR ${PROJECT_IS_TOP_LEVEL})

# 3. Build the Tests
if(PROJECT_IS_TOP_LEVEL)
  enable_testing()
  add_subdirectory(tests)

  # fails if a file isn't formatted
  find_program(CLANG_FORMAT clang-format HINTS $ENV{HOME}/.local/share/nvim/mason/bin)
  file(GLOB SOURCES CONFIGURE_DEPENDS src/*.cppm cli/*.cpp tests/*.cpp)
  add_test(NAME formatting COMMAND ${CLANG_FORMAT} --dry-run -Werror ${SOURCES})
endif()
