cmake_minimum_required(VERSION 3.21)
project(stacksort VERSION 0.1.0 LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(PS_SANITIZE "Build with AddressSanitizer and UBSan" OFF)
if (PS_SANITIZE)
    add_compile_options(-fsanitize=address,undefined
                        -fno-sanitize-recover=all
                        -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

include(FetchContent)
FetchContent_Declare(libkit
    GIT_REPOSITORY https://github.com/k-repo-dev/libkit.git
    GIT_TAG v1.0.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(libkit)

function(ps_set_options target)
    set_target_properties(${target} PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
endfunction()

add_library(ps_core STATIC
    src/core/ps_op.c
    src/core/ps_optimize.c
    src/core/ps_ops.c
    src/core/ps_parse.c
    src/core/ps_stack.c
)
target_include_directories(ps_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/core)
target_link_libraries(ps_core PUBLIC kit::kit)
ps_set_options(ps_core)

foreach(program push_swap checker visualizer)
    add_executable(${program} src/${program}/main.c)
    target_link_libraries(${program} PRIVATE ps_core)
    ps_set_options(${program})
endforeach()

add_library(ps_sort STATIC
    src/push_swap/ps_sort.c
    src/push_swap/ps_sort_large.c
    src/push_swap/ps_sort_small.c
    src/push_swap/ps_strategies.c
)
target_include_directories(ps_sort PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/push_swap)
target_link_libraries(ps_sort PUBLIC ps_core)
ps_set_options(ps_sort)
target_link_libraries(push_swap PRIVATE ps_sort)

add_library(ps_visual STATIC
    src/visualizer/ps_player.c
    src/visualizer/ps_render.c
)
target_include_directories(ps_visual PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/visualizer)
target_link_libraries(ps_visual PUBLIC ps_core)
ps_set_options(ps_visual)
target_link_libraries(visualizer PRIVATE ps_visual)

if (PROJECT_IS_TOP_LEVEL)
    enable_testing()
    add_subdirectory(tests)
endif()
