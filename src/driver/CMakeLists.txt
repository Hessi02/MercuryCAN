if(BUILD_MERCURYCAN_DRIVER STREQUAL "AT90CAN")
	target_sources(
		MercuryCAN PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/at90can/driver.cpp	
	)

	target_compile_definitions(
		MercuryCAN PRIVATE
		__MERCURYCAN_DRIVER_CLASS=At90CanDriver
	)
	
	target_compile_definitions(
		MercuryCAN PRIVATE
		__MERCURYCAN_USE_AT90CAN_DRIVER	
	)
elseif(BUILD_MERCURYCAN_DRIVER STREQUAL "SocketCAN")
	target_sources(
		MercuryCAN PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/socketcan/driver.cpp	
	)
	
	target_compile_definitions(
		MercuryCAN PRIVATE
		__MERCURYCAN_DRIVER_CLASS=SocketCanDriver
	)
	
	target_compile_definitions(
		MercuryCAN PRIVATE
		__MERCURYCAN_USE_SOCKETCAN_DRIVER	
	)
elseif(BUILD_MERCURYCAN_DRIVER STREQUAL "Mock")
	target_sources(
		MercuryCAN PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/mock/driver.cpp	
	)
	
	target_compile_definitions(
		MercuryCAN PRIVATE
		__MERCURYCAN_DRIVER_CLASS=MockDriver
	)
	
	target_compile_definitions(
		MercuryCAN PRIVATE
		__MERCURYCAN_USE_MOCK_DRIVER	
	)
endif()	
