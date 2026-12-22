cmake_minimum_required(VERSION 3.10)
project(OpenNeoUACtfRulesTests LANGUAGES CXX)

# Deliberately independent of the game's graphics, audio and networking SDK.
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()

add_executable(ctf_rules_tests
    test_ctf_rules.cpp
    ../src/world/ctf_rules.cpp
)
target_include_directories(ctf_rules_tests PRIVATE ../src)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(ctf_rules_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ctf_rules COMMAND ctf_rules_tests)

# The PlayStation prototype's rules, which the game's arena mode uses.
add_executable(flagmatch_tests
    test_flagmatch.cpp
    ../src/world/flagmatch.cpp
)
target_include_directories(flagmatch_tests PRIVATE ../src)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(flagmatch_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME flagmatch COMMAND flagmatch_tests)
