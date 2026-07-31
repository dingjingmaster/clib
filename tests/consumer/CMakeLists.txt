cmake_minimum_required(VERSION 3.20)
project(clib_consumer LANGUAGES C CXX)

enable_testing()
find_package(clib 0.1 CONFIG REQUIRED)

add_executable(consumer_static main.c)
target_link_libraries(consumer_static PRIVATE clib::static)
set_target_properties(
    consumer_static
    PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)

add_executable(consumer_shared main.cpp)
target_link_libraries(consumer_shared PRIVATE clib::shared)
set_target_properties(
    consumer_shared
    PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF
)

if(MSVC)
    set_property(
        TARGET consumer_static consumer_shared
        PROPERTY MSVC_RUNTIME_LIBRARY
        "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL"
    )
endif()

add_test(NAME consumer_static COMMAND consumer_static)
add_test(NAME consumer_shared COMMAND consumer_shared)
