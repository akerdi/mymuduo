


add_executable(echo echo.cpp)
add_executable(InetAddress_test 000_InetAddress_test.cpp)
add_executable(TcpServer000_test 001_TcpServer_test.cpp)

target_include_directories(
    mymuduo
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(echo mymuduo)
target_link_libraries(InetAddress_test mymuduo)
target_link_libraries(TcpServer000_test mymuduo)

