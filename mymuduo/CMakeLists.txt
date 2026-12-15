file(GLOB SRCS *.cpp)

add_library(mymuduo ${SRCS})

target_include_directories(mymuduo
    INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}
)
