cmake_minimum_required(VERSION 3.20)
project(VasyoogleDisk VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

# All project source and header files are stored directly in src/.
add_library(vasyoogle_common src/protocol.cpp)
target_include_directories(vasyoogle_common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_library(vasyoogle_storage src/file_storage.cpp)
target_include_directories(vasyoogle_storage PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(vasyoogle_storage PUBLIC Threads::Threads)

add_library(vasyoogle_logging src/logger.cpp)
target_include_directories(vasyoogle_logging PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_library(vasyoogle_server_core src/tcp_server.cpp)
target_include_directories(vasyoogle_server_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(vasyoogle_server_core
    PUBLIC vasyoogle_common vasyoogle_storage vasyoogle_logging Threads::Threads
)

add_executable(vasyoogle-server src/server_main.cpp)
target_link_libraries(vasyoogle-server PRIVATE vasyoogle_server_core)

add_executable(vasyoogle-cli src/client_main.cpp src/cli_client.cpp)
target_link_libraries(vasyoogle-cli PRIVATE vasyoogle_common)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    foreach(target vasyoogle_common vasyoogle_storage vasyoogle_logging
                   vasyoogle_server_core vasyoogle-server vasyoogle-cli)
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endforeach()
endif()

include(CTest)
option(VASYOOGLE_BUILD_TESTS "Build unit tests" ON)
if(BUILD_TESTING AND VASYOOGLE_BUILD_TESTS)
    find_package(Catch2 3 QUIET)
    if(NOT Catch2_FOUND)
        include(FetchContent)
        FetchContent_Declare(
            Catch2
            GIT_REPOSITORY https://github.com/catchorg/Catch2.git
            GIT_TAG v3.8.1
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(Catch2)
    endif()

    function(add_vasyoogle_module_test target source)
        add_executable(${target} ${source})
        target_include_directories(${target} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
        target_link_libraries(${target} PRIVATE Catch2::Catch2WithMain)
        if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        endif()
        include(Catch)
        catch_discover_tests(${target})
    endfunction()

    add_executable(vasyoogle-protocol-tests src/protocol_test.cpp)
    target_include_directories(vasyoogle-protocol-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(vasyoogle-protocol-tests PRIVATE vasyoogle_common Catch2::Catch2WithMain)
    add_executable(vasyoogle-storage-tests src/file_storage_test.cpp)
    target_include_directories(vasyoogle-storage-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(vasyoogle-storage-tests PRIVATE vasyoogle_storage Catch2::Catch2WithMain)
    add_executable(vasyoogle-logging-tests src/logger_test.cpp)
    target_include_directories(vasyoogle-logging-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(vasyoogle-logging-tests PRIVATE vasyoogle_logging Catch2::Catch2WithMain)
    add_executable(vasyoogle-client-tests src/client_smoke_test.cpp)
    add_executable(vasyoogle-server-tests src/server_smoke_test.cpp)
    target_link_libraries(vasyoogle-client-tests PRIVATE Catch2::Catch2WithMain)
    target_link_libraries(vasyoogle-server-tests PRIVATE Catch2::Catch2WithMain)
    add_dependencies(vasyoogle-client-tests vasyoogle-cli)
    add_dependencies(vasyoogle-server-tests vasyoogle-server)

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        foreach(target vasyoogle-protocol-tests vasyoogle-storage-tests
                       vasyoogle-logging-tests vasyoogle-client-tests vasyoogle-server-tests)
            target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        endforeach()
    endif()

    include(Catch)
    catch_discover_tests(vasyoogle-protocol-tests TEST_PREFIX "protocol:")
    catch_discover_tests(vasyoogle-storage-tests TEST_PREFIX "storage:")
    catch_discover_tests(vasyoogle-logging-tests TEST_PREFIX "logging:")
    catch_discover_tests(vasyoogle-client-tests TEST_PREFIX "client:")
    catch_discover_tests(vasyoogle-server-tests TEST_PREFIX "server:")

endif()
