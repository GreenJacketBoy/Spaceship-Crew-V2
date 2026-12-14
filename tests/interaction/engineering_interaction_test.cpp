#include <cstddef>
#include <gtest/gtest.h>
#include <memory>
#include <optional>
#include <string>
#include "crew_member_skill_updated_event.hpp"
#include "engineering_interaction.hpp"
#include "event_manager.hpp"
#include "game_state.hpp"
#include "get_crew_member.hpp"
#include "get_interaction.hpp"
#include "get_room.hpp"
#include "room_add_adjacent_room_event.hpp"
#include "room_type.hpp"
#include "skill.hpp"

#define BASIC_SETUP \
    size_t crewCapacity = 15, storageCapacity = 5; \
    GameState::getInstance().triggerSubscriptions(); \
 \
    /*          -> Room_2 (1)  <- */ \
    /* Room_1 <                   > Room_4 */ \
    /*          -> Room_3 (3)  <-  */ \
    auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent(); \
    size_t room_1 = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, 0, RoomTypeEnum::CORRIDOR, {}).value(); \
    size_t room_2 = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, 1, RoomTypeEnum::CORRIDOR, {}).value(); \
    size_t room_3 = createRoom.createRoom("test room 3", crewCapacity, storageCapacity, 3, RoomTypeEnum::CORRIDOR, {}).value(); \
    size_t room_4 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 0, RoomTypeEnum::BRIDGE, {}).value(); \
 \
    auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent(); \
   \
    RoomAddAdjacentRoomPayload payload_1 = {room_1, room_2}; \
    addAdjacent.emitEvent(payload_1); /* Room_1 <-> Room_2 */ \
     \
    RoomAddAdjacentRoomPayload payload_2 = {room_1, room_3}; \
    addAdjacent.emitEvent(payload_2); /* Room 1 <-> Room 3 */ \
 \
    RoomAddAdjacentRoomPayload payload_3 = {room_4, room_2}; \
    addAdjacent.emitEvent(payload_3); /* Room 4 <-> Room 2 */ \
 \
    RoomAddAdjacentRoomPayload payload_4 = {room_4, room_3}; \
    addAdjacent.emitEvent(payload_4); /* Room 4 <-> Room 3 */ \
 \
    auto &createCrewMember = GameState::getInstance().getEventManager()->getCreateCrewMemberEvent(); \
    size_t engineer = createCrewMember.createCrewMember("Karl", "Engineer", room_1, {}).value(); \
    CrewMemberSkillUpdatedPayload payload = {engineer, SkillType::ENGINEERING, 5, 0}; \
    GameState::getInstance().getEventManager()->getCrewMemberSkillUpdatedEvent().emitEvent(payload); \
 \
    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer).value()->getCurrentRoomId().value(), room_1); \
    ASSERT_TRUE(util::getRoom(room_1).value()->getConstInteractions().empty()); \
    ASSERT_TRUE(util::getRoom(room_2).value()->getConstInteractions().empty()); \
    ASSERT_TRUE(util::getRoom(room_3).value()->getConstInteractions().empty()); \
    ASSERT_TRUE(util::getRoom(room_4).value()->getConstInteractions().empty()); \
    auto &interactionManager = GameState::getInstance().getInteractionManager(); \


TEST(EngineeringInteraction, AlreadyThere) {
    BASIC_SETUP

    size_t room = room_1;
    size_t minimalEngineeringLevel = 5;
    size_t ticksUntilCompletion = 3;
    EngineeringDetail detail = EngineeringDetail::UNSPECIFIED;

    size_t interactionId = interactionManager->addInteraction(std::make_unique<EngineeringInteraction>(room, minimalEngineeringLevel, ticksUntilCompletion, detail));
    ASSERT_FALSE(interactionManager->getConstActiveInteractions().contains(interactionId)); // no tick() call yet = not yet added
    interactionManager->tick();
    ASSERT_TRUE(interactionManager->getConstActiveInteractions().contains(interactionId));
    const auto &engineeringInteraction = (const std::unique_ptr<EngineeringInteraction>&) interactionManager->getConstActiveInteractions().at(interactionId);

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(engineeringInteraction->getTicksUntilCompletion(), 3);
    ASSERT_TRUE(engineeringInteraction->isActive());

    ASSERT_TRUE(util::getCrewMember(engineer).value()->getConstInteractions().empty());
    ASSERT_TRUE(util::getRoom(room).value()->getConstInteractions().contains(interactionId));
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getRoomStatus(room_1).value(),
        "Awaiting Engineering work of level 5"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(engineer));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_2));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_3));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_4));

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(engineeringInteraction->getTicksUntilCompletion(), 2);
    ASSERT_TRUE(engineeringInteraction->isActive());

    ASSERT_TRUE(util::getCrewMember(engineer).value()->getConstInteractions().contains(interactionId));
    ASSERT_TRUE(util::getRoom(room).value()->getConstInteractions().contains(interactionId));
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getRoomStatus(room_1).value(),
        std::string("Having Engineering work of level 5 done on it by Crew Member #" + std::to_string(engineer) + " (2 ticks remaining)").c_str()
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(engineer).value(),
        std::string("Doing Engineering work of level 5 on Room #" + std::to_string(room) + " (2 ticks remaining)").c_str()
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_2));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_3));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_4));

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(engineeringInteraction->getTicksUntilCompletion(), 1);
    ASSERT_TRUE(engineeringInteraction->isActive());

    ASSERT_TRUE(util::getCrewMember(engineer).value()->getConstInteractions().contains(interactionId));
    ASSERT_TRUE(util::getRoom(room).value()->getConstInteractions().contains(interactionId));
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getRoomStatus(room_1).value(),
        std::string("Having Engineering work of level 5 done on it by Crew Member #" + std::to_string(engineer) + " (1 ticks remaining)").c_str()
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(engineer).value(),
        std::string("Doing Engineering work of level 5 on Room #" + std::to_string(engineer) + " (1 ticks remaining)").c_str()
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_2));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_3));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_4));

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(engineeringInteraction->getTicksUntilCompletion(), 0);
    ASSERT_TRUE(engineeringInteraction->isActive());

    ASSERT_TRUE(util::getCrewMember(engineer).value()->getConstInteractions().contains(interactionId));
    ASSERT_TRUE(util::getRoom(room).value()->getConstInteractions().contains(interactionId));
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getRoomStatus(room_1).value(),
        std::string("Having Engineering work of level 5 done on it by Crew Member #" + std::to_string(engineer) + " (0 ticks remaining)").c_str()
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(engineer).value(),
        std::string("Doing Engineering work of level 5 on Room #" + std::to_string(room) + " (0 ticks remaining)").c_str()
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_2));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_3));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_4));

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_FALSE(util::getConstInteraction(interactionId));

    ASSERT_TRUE(util::getCrewMember(engineer).value()->getConstInteractions().empty());
    ASSERT_TRUE(util::getRoom(room).value()->getConstInteractions().empty());
}

TEST(EngineeringInteraction, NotThereYet) {
    BASIC_SETUP

    size_t room = room_4;
    size_t minimalEngineeringLevel = 5;
    size_t ticksUntilCompletion = 1;
    EngineeringDetail detail = EngineeringDetail::UNSPECIFIED;

    size_t interactionId = interactionManager->addInteraction(std::make_unique<EngineeringInteraction>(room, minimalEngineeringLevel, ticksUntilCompletion, detail));
    ASSERT_FALSE(interactionManager->getConstActiveInteractions().contains(interactionId)); // no tick() call yet = not yet added
    interactionManager->tick();
    ASSERT_TRUE(interactionManager->getConstActiveInteractions().contains(interactionId));
    const auto &engineeringInteraction = (const std::unique_ptr<EngineeringInteraction>&) interactionManager->getConstActiveInteractions().at(interactionId);

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(engineeringInteraction->getTicksUntilCompletion(), 1);
    ASSERT_TRUE(engineeringInteraction->isActive());

    ASSERT_TRUE(util::getCrewMember(engineer).value()->getConstInteractions().empty());
    ASSERT_TRUE(util::getRoom(room).value()->getConstInteractions().contains(interactionId));
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getRoomStatus(room_4).value(),
        "Awaiting Engineering work of level 5"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(engineer));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_1));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_2));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_3));

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer).value()->getCurrentRoomId().value(), room_2);
    ASSERT_DOUBLE_EQ(engineeringInteraction->getTicksUntilCompletion(), 1);
    ASSERT_TRUE(engineeringInteraction->isActive());

    ASSERT_TRUE(util::getCrewMember(engineer).value()->getConstInteractions().contains(interactionId));
    ASSERT_TRUE(util::getRoom(room).value()->getConstInteractions().contains(interactionId));
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getRoomStatus(room_4).value(),
        "Awaiting Engineering work of level 5"
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(engineer).value(),
        std::string("On the way to do Engineering work of level 5 on Room #" + std::to_string(room)).c_str()
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_1));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_2));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_3));

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(engineeringInteraction->getTicksUntilCompletion(), 1);
    ASSERT_TRUE(engineeringInteraction->isActive());

    ASSERT_TRUE(util::getCrewMember(engineer).value()->getConstInteractions().contains(interactionId));
    ASSERT_TRUE(util::getRoom(room).value()->getConstInteractions().contains(interactionId));
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getRoomStatus(room_4).value(),
        "Awaiting Engineering work of level 5"
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(engineer).value(),
        std::string("On the way to do Engineering work of level 5 on Room #" + std::to_string(room)).c_str()
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_1));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_2));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_3));

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(engineeringInteraction->getTicksUntilCompletion(), 0);
    ASSERT_TRUE(engineeringInteraction->isActive());

    ASSERT_TRUE(util::getCrewMember(engineer).value()->getConstInteractions().contains(interactionId));
    ASSERT_TRUE(util::getRoom(room).value()->getConstInteractions().contains(interactionId));
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getRoomStatus(room_4).value(),
        std::string("Having Engineering work of level 5 done on it by Crew Member #" + std::to_string(engineer) + " (0 ticks remaining)").c_str()
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(engineer).value(),
        std::string("Doing Engineering work of level 5 on Room #" + std::to_string(room) + " (0 ticks remaining)").c_str()
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_1));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_2));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_3));

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer).value()->getCurrentRoomId().value(), room_4);
    ASSERT_FALSE(util::getConstInteraction(interactionId));

    ASSERT_TRUE(util::getCrewMember(engineer).value()->getConstInteractions().empty());
    ASSERT_TRUE(util::getRoom(room_1).value()->getConstInteractions().empty());
    ASSERT_TRUE(util::getRoom(room_2).value()->getConstInteractions().empty());
    ASSERT_TRUE(util::getRoom(room_3).value()->getConstInteractions().empty());
    ASSERT_TRUE(util::getRoom(room_4).value()->getConstInteractions().empty());
}

TEST(EngineeringInteraction, EngineerDeletedMidRepair) {
    BASIC_SETUP

    size_t room = room_1;
    size_t minimalEngineeringLevel = 5;
    size_t ticksUntilCompletion = 3;
    EngineeringDetail detail = EngineeringDetail::UNSPECIFIED;

    size_t interactionId = interactionManager->addInteraction(std::make_unique<EngineeringInteraction>(room, minimalEngineeringLevel, ticksUntilCompletion, detail));
    ASSERT_FALSE(interactionManager->getConstActiveInteractions().contains(interactionId)); // no tick() call yet = not yet added
    interactionManager->tick();
    ASSERT_TRUE(interactionManager->getConstActiveInteractions().contains(interactionId));
    const auto &engineeringInteraction = (const std::unique_ptr<EngineeringInteraction>&) interactionManager->getConstActiveInteractions().at(interactionId);

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(engineeringInteraction->getTicksUntilCompletion(), 3);
    ASSERT_TRUE(engineeringInteraction->isActive());

    ASSERT_TRUE(util::getCrewMember(engineer).value()->getConstInteractions().empty());
    ASSERT_TRUE(util::getRoom(room).value()->getConstInteractions().contains(interactionId));
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getRoomStatus(room_1).value(),
        "Awaiting Engineering work of level 5"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(engineer));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_2));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_3));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_4));

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(engineeringInteraction->getTicksUntilCompletion(), 2);
    ASSERT_TRUE(engineeringInteraction->isActive());

    ASSERT_TRUE(util::getCrewMember(engineer).value()->getConstInteractions().contains(interactionId));
    ASSERT_TRUE(util::getRoom(room).value()->getConstInteractions().contains(interactionId));
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getRoomStatus(room_1).value(),
        std::string("Having Engineering work of level 5 done on it by Crew Member #" + std::to_string(engineer) + " (2 ticks remaining)").c_str()
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(engineer).value(),
        std::string("Doing Engineering work of level 5 on Room #" + std::to_string(room) + " (2 ticks remaining)").c_str()
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_2));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_3));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_4));

    GameState::getInstance().getEventManager()->getCrewMemberDeletedEvent().deleteCrewMember(engineer);

    for (size_t i = 0; i < 100; i++) {
        interactionManager->tick();
    
        ASSERT_DOUBLE_EQ(engineeringInteraction->getTicksUntilCompletion(), 2);
        ASSERT_TRUE(engineeringInteraction->isActive());
    
        ASSERT_FALSE(util::getCrewMember(engineer));
        ASSERT_TRUE(util::getRoom(room).value()->getConstInteractions().contains(interactionId));
        ASSERT_STREQ(
            util::getConstInteraction(interactionId).value()->getRoomStatus(room_1).value(),
            "Awaiting Engineering work of level 5"
        );
        ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(engineer));
        ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_2));
        ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_3));
        ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_4));
    }

    size_t engineer_2 = createCrewMember.createCrewMember("Karl 2", "Engineer 2", room_2, {}).value(); \
    CrewMemberSkillUpdatedPayload payload2 = {engineer_2, SkillType::ENGINEERING, 5, 0}; \
    GameState::getInstance().getEventManager()->getCrewMemberSkillUpdatedEvent().emitEvent(payload2); \

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer_2).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(engineeringInteraction->getTicksUntilCompletion(), 2);
    ASSERT_TRUE(engineeringInteraction->isActive());

    ASSERT_TRUE(util::getCrewMember(engineer_2).value()->getConstInteractions().contains(interactionId));
    ASSERT_TRUE(util::getRoom(room).value()->getConstInteractions().contains(interactionId));
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getRoomStatus(room_1).value(),
        "Awaiting Engineering work of level 5"
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(engineer_2).value(),
        std::string("On the way to do Engineering work of level 5 on Room #" + std::to_string(room)).c_str()
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_2));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_3));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_4));

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer_2).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(engineeringInteraction->getTicksUntilCompletion(), 1);
    ASSERT_TRUE(engineeringInteraction->isActive());

    ASSERT_TRUE(util::getCrewMember(engineer_2).value()->getConstInteractions().contains(interactionId));
    ASSERT_TRUE(util::getRoom(room).value()->getConstInteractions().contains(interactionId));
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getRoomStatus(room_1).value(),
        std::string("Having Engineering work of level 5 done on it by Crew Member #" + std::to_string(engineer_2) + " (1 ticks remaining)").c_str()
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(engineer_2).value(),
        std::string("Doing Engineering work of level 5 on Room #" + std::to_string(room) + " (1 ticks remaining)").c_str()
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_2));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_3));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_4));

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer_2).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(engineeringInteraction->getTicksUntilCompletion(), 0);
    ASSERT_TRUE(engineeringInteraction->isActive());

    ASSERT_TRUE(util::getCrewMember(engineer_2).value()->getConstInteractions().contains(interactionId));
    ASSERT_TRUE(util::getRoom(room).value()->getConstInteractions().contains(interactionId));
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getRoomStatus(room_1).value(),
        std::string("Having Engineering work of level 5 done on it by Crew Member #" + std::to_string(engineer_2) + " (0 ticks remaining)").c_str()
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(engineer_2).value(),
        std::string("Doing Engineering work of level 5 on Room #" + std::to_string(room) + " (0 ticks remaining)").c_str()
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_2));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_3));
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getRoomStatus(room_4));


    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(engineer_2).value()->getCurrentRoomId().value(), room_1);
    ASSERT_FALSE(util::getConstInteraction(interactionId));

    ASSERT_TRUE(util::getCrewMember(engineer_2).value()->getConstInteractions().empty());
    ASSERT_TRUE(util::getRoom(room_1).value()->getConstInteractions().empty());
    ASSERT_TRUE(util::getRoom(room_2).value()->getConstInteractions().empty());
    ASSERT_TRUE(util::getRoom(room_3).value()->getConstInteractions().empty());
    ASSERT_TRUE(util::getRoom(room_4).value()->getConstInteractions().empty());
}
