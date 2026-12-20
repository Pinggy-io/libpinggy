# Builds the connect smoke test against an unpacked libpinggy release archive.
# runSmokeTest.sh and runSmokeTest.ps1 configure it. It is not part of the
# main build: it tests the archive that the SDKs download, not the source tree.

cmake_minimum_required(VERSION 3.15)

project(pinggysmoketest C)

set(PINGGY_LIB_DIR "" CACHE PATH "Folder of an unpacked libpinggy release archive")
if(NOT PINGGY_LIB_DIR)
    message(FATAL_ERROR "Set PINGGY_LIB_DIR to the folder of an unpacked libpinggy release archive")
endif()
file(TO_CMAKE_PATH "${PINGGY_LIB_DIR}" PINGGY_LIB_DIR)

# pinggy.lib on Windows is the import library of pinggy.dll.
find_library(PINGGY_LIBRARY NAMES pinggy PATHS ${PINGGY_LIB_DIR} NO_DEFAULT_PATH)
if(NOT PINGGY_LIBRARY)
    message(FATAL_ERROR "No pinggy library in ${PINGGY_LIB_DIR}")
endif()

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

add_executable(connect_smoke connect_smoke.c)
target_include_directories(connect_smoke PRIVATE ${PINGGY_LIB_DIR})
target_link_libraries(connect_smoke PRIVATE ${PINGGY_LIBRARY} Threads::Threads)

# The generator expression stops multi-config generators such as Visual Studio
# from adding a folder per configuration, so the program is always in bin.
set_target_properties(connect_smoke PROPERTIES
    C_STANDARD 99
    RUNTIME_OUTPUT_DIRECTORY $<1:${CMAKE_BINARY_DIR}/bin>
    BUILD_RPATH ${PINGGY_LIB_DIR}
)

if(WIN32)
    target_link_libraries(connect_smoke PRIVATE ws2_32)
    # Windows loads pinggy.dll from the program's folder.
    add_custom_command(TARGET connect_smoke POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${PINGGY_LIB_DIR}/pinggy.dll $<TARGET_FILE_DIR:connect_smoke>
    )
endif()
