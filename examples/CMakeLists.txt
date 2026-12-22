


add_executable(echo echo.cpp)
add_executable(InetAddress_test 000_InetAddress_test.cpp)
add_executable(TcpServer000_test 001_TcpServer_test.cpp)
add_executable(Basic2_test Basic2_test.cpp)
add_executable(Listen_test 003_Listen.cpp)
add_executable(LoopAndAccept_test 004_LoopAndAccept.cpp)
add_executable(ConnectionReadAndCloseWithRW_test 005_ConnectionReadAndCloseWithRW.cpp)

target_include_directories(
    mymuduo
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(echo mymuduo)
target_link_libraries(InetAddress_test mymuduo)
target_link_libraries(TcpServer000_test mymuduo)
target_link_libraries(Basic2_test mymuduo)
target_link_libraries(Listen_test mymuduo)
target_link_libraries(LoopAndAccept_test mymuduo)
target_link_libraries(ConnectionReadAndCloseWithRW_test mymuduo)
