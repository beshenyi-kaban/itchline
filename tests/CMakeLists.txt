find_package(GTest QUIET)

if(GTest_FOUND)
    add_executable(itchline_tests
        test_parser.cpp
        test_book.cpp
        test_sequencer.cpp
        test_vwap.cpp
    )
    target_link_libraries(itchline_tests PRIVATE itchline GTest::gtest GTest::gtest_main)
    add_test(NAME itchline_tests COMMAND itchline_tests)
endif()
