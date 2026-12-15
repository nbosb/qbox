macro(gs_add_test test)
    add_executable(${test} ${test}.cc)
     target_link_libraries(${test} PRIVATE gtest gmock router container_builder gs_memory qbox-common)
    add_test(NAME ${test} COMMAND ${test} --gs_luafile ${CMAKE_CURRENT_SOURCE_DIR}/conf.lua)
    set_tests_properties(${test} PROPERTIES TIMEOUT 30)
endmacro()

gs_add_test(container_builder-tests)

# loaded at runtime through dylib_path, so it is not linked but has to be built
add_dependencies(container_builder-tests uart-pl011)
