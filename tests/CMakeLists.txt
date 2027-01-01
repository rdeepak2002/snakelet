include(FetchContent)
FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.16.1
  GIT_SHALLOW TRUE
  SYSTEM
)
FetchContent_MakeAvailable(Catch2)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)

file(GLOB TESTS CONFIGURE_DEPENDS *.cpp)
add_executable(tests ${TESTS})
target_link_libraries(tests PRIVATE snakelet_lib Catch2::Catch2WithMain)
target_compile_options(tests PRIVATE -Wall -Wextra)
set_target_properties(tests PROPERTIES COMPILE_WARNING_AS_ERROR ON)
catch_discover_tests(tests)
