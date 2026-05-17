add_executable(fde_tests test_fde.cpp)
target_link_libraries(fde_tests PRIVATE fde_core doctest::doctest)
target_include_directories(fde_tests PRIVATE ${CMAKE_SOURCE_DIR}/include)

add_test(NAME fde_tests COMMAND fde_tests)
