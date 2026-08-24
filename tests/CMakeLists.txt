add_executable(test_protocol test_protocol.cpp
    ${CMAKE_SOURCE_DIR}/src/general.cpp
    ${CMAKE_SOURCE_DIR}/src/protocol.cpp
    ${CMAKE_SOURCE_DIR}/src/simulator.cpp
)

target_link_libraries(test_protocol PRIVATE Threads::Threads)

add_test(NAME ProtocolTests COMMAND test_protocol)
