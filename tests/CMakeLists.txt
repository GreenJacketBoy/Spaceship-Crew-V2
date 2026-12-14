add_executable(spaceship_test
    hello_test.cpp
    room_test.cpp
    crew_member_test.cpp
    skill_test.cpp
    space_ship_test.cpp
    event_manager_test.cpp
    skills_lookup_test.cpp
    pathfind_test.cpp
    pathfind_room_type_test.cpp
    interaction/medical_interaction_test.cpp
    interaction/engineering_interaction_test.cpp
    interaction/interaction_manager_test.cpp
)

find_package(GTest REQUIRED) # Find GTest

target_link_libraries(spaceship_test
    Qt6::Core 
    Qt6::Gui 
    Qt6::Qml 
    Qt6::Quick
    GTest::gtest_main
    SpaceshipCrewV2_Lib
)

target_compile_options(spaceship_test PRIVATE --coverage)
target_link_options(spaceship_test PRIVATE --coverage)

include(GoogleTest)
gtest_discover_tests(spaceship_test)
