if (BUILD_MERCURYCAN_DRIVER STREQUAL "AT90CAN")

add_executable(
    at90can128_example.elf 
    ${CMAKE_CURRENT_SOURCE_DIR}/at90can128/main.cpp 
)

target_link_libraries(
    at90can128_example.elf PRIVATE 
    MercuryCAN
)

elseif(BUILD_MERCURYCAN_DRIVER STREQUAL "SocketCAN")

add_executable(
    socketcan_example
    ${CMAKE_CURRENT_SOURCE_DIR}/socketcan/main.cpp 
)

target_link_libraries(
    socketcan_example PRIVATE 
    MercuryCAN
)

endif()
