if (NOT MOCK_SOURCES)

#add_executable(relays.elf ${CMAKE_CURRENT_SOURCE_DIR}/relays/relays.cpp)
#target_link_libraries(relays.elf PRIVATE MercuryCAN)
#target_include_directories(relays.elf PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
#embed_dbc(relays.elf ${CMAKE_CURRENT_SOURCE_DIR}/relays/database.dbc DBC)

endif()