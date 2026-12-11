qt_add_executable(core-tests
    PeerModelTest.cpp
)

target_link_libraries(core-tests PRIVATE
    Qt6::Test
    core
)

add_test(NAME core-tests COMMAND core-tests)
