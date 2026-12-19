function(ps_add_test name)
    add_executable(${name} ${name}.c)
    target_link_libraries(${name} PRIVATE ps_core)
    ps_set_options(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT 10)
endfunction()


ps_add_test(test_stack)
ps_add_test(test_parse)

get_target_property(KIT_SOURCES kit SOURCES)
add_library(kit_alloc_fail STATIC ${KIT_SOURCES})
target_include_directories(kit_alloc_fail PUBLIC ${libkit_SOURCE_DIR}/include)
target_compile_definitions(kit_alloc_fail PRIVATE malloc=ps_test_malloc)
set_target_properties(kit_alloc_fail PROPERTIES C_STANDARD 11 C_EXTENSIONS OFF)
target_compile_options(kit_alloc_fail PRIVATE -fno-builtin)

get_target_property(PS_CORE_SOURCES ps_core SOURCES)
list(TRANSFORM PS_CORE_SOURCES PREPEND ${PROJECT_SOURCE_DIR}/)
add_library(ps_core_alloc_fail STATIC ${PS_CORE_SOURCES})
target_include_directories(ps_core_alloc_fail PUBLIC ${PROJECT_SOURCE_DIR}/src/core)
target_link_libraries(ps_core_alloc_fail PUBLIC kit_alloc_fail)
target_compile_definitions(ps_core_alloc_fail PRIVATE malloc=ps_test_malloc)
ps_set_options(ps_core_alloc_fail)

get_target_property(PS_SORT_SOURCES ps_sort SOURCES)
list(TRANSFORM PS_SORT_SOURCES PREPEND ${PROJECT_SOURCE_DIR}/)
add_library(ps_sort_alloc_fail STATIC ${PS_SORT_SOURCES})
target_include_directories(ps_sort_alloc_fail PUBLIC ${PROJECT_SOURCE_DIR}/src/push_swap)
target_link_libraries(ps_sort_alloc_fail PUBLIC ps_core_alloc_fail)
target_compile_definitions(ps_sort_alloc_fail PRIVATE malloc=ps_test_malloc)
ps_set_options(ps_sort_alloc_fail)

add_executable(test_alloc_fail test_alloc_fail.c)
target_link_libraries(test_alloc_fail PRIVATE ps_sort_alloc_fail)
ps_set_options(test_alloc_fail)
add_test(NAME test_alloc_fail COMMAND test_alloc_fail)
set_tests_properties(test_alloc_fail PROPERTIES TIMEOUT 10)

ps_add_test(test_instructions)

set(PS_RUN ${CMAKE_CURRENT_SOURCE_DIR}/run_program.sh)
add_test(NAME checker_ok COMMAND sh ${PS_RUN} $<TARGET_FILE:checker>
    "rra\\npb\\nsa\\nrra\\npa\\n" "OK\\n" "" 0 3 2 1 0)
add_test(NAME checker_ko COMMAND sh ${PS_RUN} $<TARGET_FILE:checker>
    "sa\\nrra\\npb\\n" "KO\\n" "" 0 3 2 1 0)
add_test(NAME checker_bad_number COMMAND sh ${PS_RUN} $<TARGET_FILE:checker>
    "" "" "Error\\n" 1 3 2 one 0)
add_test(NAME checker_empty_argument COMMAND sh ${PS_RUN} $<TARGET_FILE:checker>
    "" "" "Error\\n" 1 "" 1)
add_test(NAME checker_bad_instruction COMMAND sh ${PS_RUN} $<TARGET_FILE:checker>
    "sa\\nra \\n" "" "Error\\n" 1 2 1)
add_test(NAME checker_no_final_newline COMMAND sh ${PS_RUN} $<TARGET_FILE:checker>
    "sa" "" "Error\\n" 1 2 1)
add_test(NAME checker_sorted_no_instructions COMMAND sh ${PS_RUN}
    $<TARGET_FILE:checker> "" "OK\\n" "" 0 1 2 3)
add_test(NAME checker_no_arguments COMMAND sh ${PS_RUN} $<TARGET_FILE:checker>
    "sa\\n" "" "" 0)
set_tests_properties(checker_ok checker_ko checker_bad_number
    checker_empty_argument checker_bad_instruction checker_no_final_newline
    checker_sorted_no_instructions checker_no_arguments
    PROPERTIES TIMEOUT 10)

add_executable(test_visualizer test_visualizer.c)
target_link_libraries(test_visualizer PRIVATE ps_visual)
ps_set_options(test_visualizer)
add_test(NAME test_visualizer COMMAND test_visualizer)
set_tests_properties(test_visualizer PROPERTIES TIMEOUT 10)

add_executable(test_sort_small test_sort_small.c)
target_link_libraries(test_sort_small PRIVATE ps_sort)
ps_set_options(test_sort_small)
add_test(NAME test_sort_small COMMAND test_sort_small)
set_tests_properties(test_sort_small PROPERTIES TIMEOUT 10)

add_test(NAME push_swap_into_checker COMMAND sh -c "\"$1\" 2 1 3 | \"$2\" 2 1 3"
    sh $<TARGET_FILE:push_swap> $<TARGET_FILE:checker>)
set_tests_properties(push_swap_into_checker PROPERTIES
    PASS_REGULAR_EXPRESSION "^OK\n$" TIMEOUT 10)
add_test(NAME push_swap_sorted COMMAND sh ${PS_RUN} $<TARGET_FILE:push_swap>
    "" "" "" 0 1 2 3)
add_test(NAME push_swap_no_arguments COMMAND sh ${PS_RUN}
    $<TARGET_FILE:push_swap> "" "" "" 0)
add_test(NAME push_swap_error COMMAND sh ${PS_RUN} $<TARGET_FILE:push_swap>
    "" "" "Error\\n" 1 3 2 one 0)
add_test(NAME push_swap_swap COMMAND sh ${PS_RUN} $<TARGET_FILE:push_swap>
    "" "sa\\n" "" 0 2 1 3)
set_tests_properties(push_swap_sorted push_swap_no_arguments push_swap_error
    push_swap_swap PROPERTIES TIMEOUT 10)

add_executable(test_sort_large test_sort_large.c)
target_link_libraries(test_sort_large PRIVATE ps_sort)
ps_set_options(test_sort_large)
add_test(NAME test_sort_large COMMAND test_sort_large)
set_tests_properties(test_sort_large PROPERTIES TIMEOUT 10)

add_test(NAME push_swap_large_into_checker COMMAND sh -c
    "p=$1; c=$2; shift 2; \"$p\" \"$@\" | \"$c\" \"$@\"" sh
    $<TARGET_FILE:push_swap> $<TARGET_FILE:checker>
    12 -7 300 45 0 -2147483648 2147483647 8 99 -40 17 5)
set_tests_properties(push_swap_large_into_checker PROPERTIES
    PASS_REGULAR_EXPRESSION "^OK\n$" TIMEOUT 10)

ps_add_test(test_optimize)

add_executable(test_strategies test_strategies.c)
target_link_libraries(test_strategies PRIVATE ps_sort)
ps_set_options(test_strategies)
add_test(NAME test_strategies COMMAND test_strategies)
set_tests_properties(test_strategies PROPERTIES TIMEOUT 10)

add_executable(bench bench.c)
target_link_libraries(bench PRIVATE ps_sort)
ps_set_options(bench)
add_test(NAME bench_100 COMMAND bench 100 100 699)
add_test(NAME bench_500 COMMAND bench 500 100 5500)
set_tests_properties(bench_100 bench_500 PROPERTIES TIMEOUT 10)
