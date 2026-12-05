if (DRIVER_SYS STREQUAL "AT90CAN128")

add_executable(ltiSystem.elf ${CMAKE_CURRENT_SOURCE_DIR}/ltiSystem/main.cpp ${CMAKE_CURRENT_SOURCE_DIR}/ltiSystem/system.cpp)
target_link_libraries(ltiSystem.elf PRIVATE MercuryCAN)

endif()