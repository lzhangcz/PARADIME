include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(paradime_host_tests test_foundation.cpp test_ring_buffer.cpp test_list.cpp test_crc.cpp test_timer.cpp test_scheduler.cpp test_os.cpp test_monitoring.cpp test_state_machine.cpp test_cobs.cpp test_frame.cpp test_hardware_interfaces.cpp)

target_link_libraries(paradime_host_tests PRIVATE paradime::core GTest::gtest_main)

target_include_directories(paradime_host_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

set_target_properties(
    paradime_host_tests
    PROPERTIES CXX_STANDARD 17
               CXX_STANDARD_REQUIRED ON)

include(GoogleTest)
gtest_discover_tests(paradime_host_tests)
