if(CMAKE_PRESET_NAME STREQUAL "avr")

add_executable(ltiSystem.elf ${CMAKE_CURRENT_SOURCE_DIR}/ltiSystem/main.cpp ${CMAKE_CURRENT_SOURCE_DIR}/ltiSystem/system.cpp)
target_link_libraries(ltiSystem.elf PRIVATE MercuryCAN)

endif()