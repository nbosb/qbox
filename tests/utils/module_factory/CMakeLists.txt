# A library that is not linked to the test: its modules are found by loading the library at run time
add_library(mf_dynlib SHARED mf_dynlib.cc)
set_target_properties(mf_dynlib PROPERTIES PREFIX "")
target_link_libraries(mf_dynlib PRIVATE qbox-common)

add_executable(module_factory_test module_factory_test.cc)
# the modules defined in the test are found through the symbols exported by the executable
set_target_properties(module_factory_test PROPERTIES ENABLE_EXPORTS ON)
target_link_libraries(module_factory_test PRIVATE qbox-common gtest gmock)
add_dependencies(module_factory_test mf_dynlib)
# the library name without extension, as in the 'dylib_path' of a module configuration
target_compile_definitions(module_factory_test PRIVATE MF_DYNLIB="$<TARGET_FILE_DIR:mf_dynlib>/mf_dynlib")
add_test(NAME module_factory_test COMMAND module_factory_test)
set_tests_properties(module_factory_test PROPERTIES TIMEOUT 30)
