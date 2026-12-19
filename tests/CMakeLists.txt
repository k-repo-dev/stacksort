function(ps_add_test name)
    add_executable(${name} ${name}.c)
    target_link_libraries(${name} PRIVATE ps_core)
    ps_set_options(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT 10)
endfunction()


ps_add_test(test_stack)

get_target_property(PS_CORE_SOURCES ps_core SOURCES)
list(TRANSFORM PS_CORE_SOURCES PREPEND ${PROJECT_SOURCE_DIR}/)
add_library(ps_core_alloc_fail STATIC ${PS_CORE_SOURCES})
target_include_directories(ps_core_alloc_fail PUBLIC ${PROJECT_SOURCE_DIR}/src/core)
target_link_libraries(ps_core_alloc_fail PUBLIC kit::kit)
target_compile_definitions(ps_core_alloc_fail PRIVATE malloc=ps_test_malloc)
ps_set_options(ps_core_alloc_fail)

add_executable(test_alloc_fail test_alloc_fail.c)
target_link_libraries(test_alloc_fail PRIVATE ps_core_alloc_fail)
ps_set_options(test_alloc_fail)
add_test(NAME test_alloc_fail COMMAND test_alloc_fail)
set_tests_properties(test_alloc_fail PROPERTIES TIMEOUT 10)
