add_executable(tacview_wrapper
    main.cpp
    tacview_server.cpp
    tacview_server.h
    acmi_formatter.cpp
    acmi_formatter.h
)

if(WIN32)
    target_link_libraries(tacview_wrapper PRIVATE ws2_32)
else()
    target_link_libraries(tacview_wrapper PRIVATE pthread rt)
endif()

target_include_directories(tacview_wrapper PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)
