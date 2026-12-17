cmake_minimum_required(VERSION 3.20)

project(dbms)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


include(CTest)
include(FetchContent)

if(BUILD_TESTING)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    )

    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

    FetchContent_MakeAvailable(googletest)

    include(GoogleTest)
endif()

add_library(dbms_lib
    src/dbEngine.cpp
    src/catalog.cpp
    src/executor.cpp
    src/result.cpp
    src/shell.cpp

    src/parser/parser.cpp
    src/parser/tokenizer.cpp

    src/storage/table.cpp
    src/storage/types.cpp
    src/storage/diskManager.cpp

    src/persistence/binaryReader.cpp
    src/persistence/binaryWriter.cpp
    src/persistence/persistenceManager.cpp

)
target_include_directories(dbms_lib PUBLIC include)
if(MSVC)
target_compile_options(dbms_lib PRIVATE /W4)
else()
target_compile_options(dbms_lib PRIVATE
-Wall
-Wextra
-Wpedantic
)
endif()

add_executable(dbms
    src/main.cpp
)
target_link_libraries(dbms PRIVATE dbms_lib)

add_executable(parser_debug
    debug/parser_debug.cpp
 )
target_link_libraries(parser_debug PRIVATE dbms_lib)

add_executable(storage_debug
     debug/storage_debug.cpp
)
target_link_libraries(storage_debug PRIVATE dbms_lib)

add_executable(executor_debug
 debug/executor_debug.cpp
 )
target_link_libraries(executor_debug PRIVATE dbms_lib)

add_executable(integration_debug
 debug/integration_debug.cpp
 )
target_link_libraries(integration_debug PRIVATE dbms_lib)

add_executable(persistence_debug
 debug/persistence_debug.cpp
 )
target_link_libraries(persistence_debug PRIVATE dbms_lib)

if(BUILD_TESTING)

    add_executable(storage_tests
        tests/storage_tests.cpp
    )
    target_link_libraries(storage_tests
        PRIVATE
        dbms_lib
        GTest::gtest_main
    )
    gtest_discover_tests(storage_tests)


    add_executable(executor_tests
        tests/executor_tests.cpp
    )
    target_link_libraries(executor_tests
        PRIVATE
        dbms_lib
        GTest::gtest_main
    )
    gtest_discover_tests(executor_tests)


    add_executable(persistence_tests
        tests/persistence_tests.cpp
    )
    target_link_libraries(persistence_tests
        PRIVATE
        dbms_lib
        GTest::gtest_main
    )
    gtest_discover_tests(persistence_tests)

    add_executable(diskManagerTests
    tests/diskManager_tests.cpp
    )
    target_link_libraries(diskManagerTests
        PRIVATE
        dbms_lib
        GTest::gtest_main
    )
    gtest_discover_tests(diskManagerTests)

endif()

# cmake -G "MinGW Makefiles" -B build