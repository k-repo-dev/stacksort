function(ps_add_test name)
    add_executable(${name} ${name}.c)
    target_link_libraries(${name} PRIVATE ps_core)
    ps_set_options(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT 10)
endfunction()

ps_add_test(test_core)
