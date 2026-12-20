qt_add_executable(auth-client-tests AuthClientTest.cpp)
target_link_libraries(auth-client-tests PRIVATE Qt6::Test core)
add_test(NAME auth-client-tests COMMAND auth-client-tests)

qt_add_executable(call-tests CallTest.cpp)
target_link_libraries(call-tests PRIVATE Qt6::Test core)
add_test(NAME call-tests COMMAND call-tests)

qt_add_executable(call-media-tests CallMediaTest.cpp)
target_link_libraries(call-media-tests PRIVATE Qt6::Test core LibJuice::LibJuice)
add_test(NAME call-media-tests COMMAND call-media-tests)
