cmake_minimum_required(VERSION 3.20)
add_compile_definitions(CROW_DISABLE_STATIC_DIR)
project(SmartTravelPlanner LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ----------------------------------------------------------------------------
# 1. Standalone Asio (header-only)
# ----------------------------------------------------------------------------
find_path(ASIO_INCLUDE_DIR asio.hpp
    HINTS
        "C:/msys64/ucrt64/include"
        "C:/vcpkg/installed/x64-windows/include"
)
if(NOT ASIO_INCLUDE_DIR)
    message(FATAL_ERROR "asio.hpp not found. Install mingw-w64-ucrt-x86_64-asio or vcpkg asio.")
endif()
message(STATUS "Found Asio include dir: ${ASIO_INCLUDE_DIR}")

# ----------------------------------------------------------------------------
# 2. Crow C++ Web Framework (fetched header-only via FetchContent)
# ----------------------------------------------------------------------------
include(FetchContent)
set(CROW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CROW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(CROW_USE_BOOST      OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    Crow
    GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
    GIT_TAG        v1.3.5
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(Crow)

# ----------------------------------------------------------------------------
# 3. MySQL 8.4 C Client Library (headers + libmysql)
# ----------------------------------------------------------------------------
set(MYSQL_ROOT_DIR "C:/Program Files/MySQL/MySQL Server 8.4" CACHE PATH "MySQL 8.4 installation directory")
find_path(MYSQL_INCLUDE_DIR mysql.h
    HINTS "${MYSQL_ROOT_DIR}/include"
)
find_library(MYSQL_LIBRARY
    NAMES libmysql mysqlclient
    HINTS "${MYSQL_ROOT_DIR}/lib"
)
if(NOT MYSQL_INCLUDE_DIR OR NOT MYSQL_LIBRARY)
    message(FATAL_ERROR "MySQL 8.4 headers/library not found under ${MYSQL_ROOT_DIR}")
endif()
message(STATUS "Found MySQL include: ${MYSQL_INCLUDE_DIR}")
message(STATUS "Found MySQL library: ${MYSQL_LIBRARY}")

# ----------------------------------------------------------------------------
# 4. Core Data Structures & Algorithms Static Library
# ----------------------------------------------------------------------------
add_library(travel_core STATIC
    src/graph.cpp
    src/hash_table.cpp
    src/linked_list.cpp
    src/queue.cpp
    src/stack.cpp
    src/algorithms.cpp
)

target_include_directories(travel_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

# ----------------------------------------------------------------------------
# 5. Main Server Executable
# ----------------------------------------------------------------------------
add_executable(smart_travel_planner
    src/main.cpp
    src/config.cpp
    src/database.cpp
    src/security.cpp
    src/services/auth_service.cpp
    src/services/catalog_service.cpp
    src/services/planning_service.cpp
    src/controllers/auth_controller.cpp
    src/controllers/destination_controller.cpp
    src/controllers/trip_booking_controller.cpp
    src/controllers/admin_controller.cpp
    src/controllers/page_controller.cpp
)

target_include_directories(smart_travel_planner PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${ASIO_INCLUDE_DIR}"
    "${MYSQL_INCLUDE_DIR}"
)

target_link_libraries(smart_travel_planner PRIVATE
    travel_core
    Crow::Crow
    "${MYSQL_LIBRARY}"
)

# ----------------------------------------------------------------------------
# 6. Phase 4 Data Structures Test Executable
# ----------------------------------------------------------------------------
add_executable(test_ds
    tests/test_data_structures.cpp
)

target_link_libraries(test_ds PRIVATE
    travel_core
)

if(WIN32)
    target_compile_definitions(smart_travel_planner PRIVATE
        _WIN32_WINNT=0x0A00
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        ASIO_STANDALONE
    )
    target_link_libraries(smart_travel_planner PRIVATE ws2_32 mswsock)

    # Copy MySQL and MinGW UCRT64 runtime DLLs next to the executables
    get_filename_component(MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach(target_name smart_travel_planner test_ds)
        foreach(dll_path
            "${MYSQL_ROOT_DIR}/lib/libmysql.dll"
            "${MYSQL_ROOT_DIR}/bin/libssl-3-x64.dll"
            "${MYSQL_ROOT_DIR}/bin/libcrypto-3-x64.dll"
            "${MINGW_BIN_DIR}/libgcc_s_seh-1.dll"
            "${MINGW_BIN_DIR}/libstdc++-6.dll"
            "${MINGW_BIN_DIR}/libwinpthread-1.dll"
        )
            if(EXISTS "${dll_path}")
                add_custom_command(TARGET ${target_name} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${dll_path}"
                        "$<TARGET_FILE_DIR:${target_name}>"
                )
            endif()
        endforeach()
    endforeach()
endif()
