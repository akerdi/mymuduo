


add_executable(echo echo.cpp)

target_include_directories(
    mymuduo
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(echo mymuduo)

