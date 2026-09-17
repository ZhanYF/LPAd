add_library(lpad-drivers STATIC)

target_include_directories(lpad-drivers
	PUBLIC
		${CMAKE_CURRENT_SOURCE_DIR}/..
		${CMAKE_CURRENT_SOURCE_DIR}/../include
		${CMAKE_CURRENT_SOURCE_DIR}/../lpac
		${GBINDER_INCLUDE_DIRS}
		${GLIB_INCLUDE_DIRS}
		${MBIM_INCLUDE_DIRS}
)

if (LPAD_ENABLE_GBINDER)
	target_sources(lpad-drivers PRIVATE
		gbinder/gbinder.cpp
		gbinder/gbindermodem.cpp
		gbinder/gbinderinterface.cpp
	)
	target_compile_definitions(lpad-drivers PUBLIC LPAD_ENABLE_GBINDER)
	target_link_libraries(lpad-drivers PUBLIC ${GBINDER_LIBRARIES} ${GLIB_LIBRARIES})
endif ()

if (LPAD_ENABLE_MBIM)
	target_sources(lpad-drivers PRIVATE
		mbim/mbim.cpp
		mbim/mbimmodem.cpp
		mbim/mbiminterface.cpp
	)
	target_compile_definitions(lpad-drivers PUBLIC LPAD_ENABLE_MBIM)
	target_link_libraries(lpad-drivers PUBLIC ${MBIM_LIBRARIES})
endif ()
