add_executable(simulator
    main.cpp
    aircraft_simulator.cpp
    aircraft_simulator.h
)

if(WIN32)
    target_link_libraries(simulator PRIVATE)
else()
    target_link_libraries(simulator PRIVATE pthread rt)
endif()

target_include_directories(simulator PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)
