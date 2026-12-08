#include <cstddef>
#include <gtest/gtest.h>
#include <optional>
#include "corridor.hpp"
#include "airlock.hpp"
#include "crew_member_moved_event.hpp"
#include "crew_member_skill_updated_event.hpp"
#include "event_manager.hpp"
#include "game_state.hpp"
#include "get_crew_member.hpp"
#include "get_room.hpp"
#include "medical_interaction.hpp"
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
    size_t room_4 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value(); \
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
    size_t injured = createCrewMember.createCrewMember("James", "Pilot", room_1, {}).value(); \
    size_t unusedHealer = createCrewMember.createCrewMember("Tendi", "Medical Team", room_3, {}).value(); \
    CrewMemberSkillUpdatedPayload payload = {unusedHealer, SkillType::MEDICAL, 5, 0}; \
    GameState::getInstance().getEventManager()->getCrewMemberSkillUpdatedEvent().emitEvent(payload); \
 \
    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1); \
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3); \


TEST(MedicalInteraction, CanMoveMedbayNotRequiredNoEmergency) {
    BASIC_SETUP

    size_t minimalMedicalLevel = 5;
    bool canMove = true;
    bool isMedbayRequired = false;
    std::optional<size_t> ticksBeforeDeath;
    Injury injury = Injury::UNSPECIFIED;

    MedicalInteraction medicalInteraction = MedicalInteraction(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury);

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_FALSE(medicalInteraction.getTicksBeforeDeath());

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_2);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_FALSE(medicalInteraction.getTicksBeforeDeath());

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_FALSE(medicalInteraction.getTicksBeforeDeath());

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_FALSE(medicalInteraction.getTicksBeforeDeath());
}

TEST(MedicalInteraction, CanMoveMedbayRequiredWithEmergency) {
    BASIC_SETUP

    size_t minimalMedicalLevel = 5;
    bool canMove = true;
    bool isMedbayRequired = true;
    std::optional<size_t> ticksBeforeDeath = 10;
    Injury injury = Injury::UNSPECIFIED;

    MedicalInteraction medicalInteraction = MedicalInteraction(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury);

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_TRUE(medicalInteraction.getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 10);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_2);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_TRUE(medicalInteraction.getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 9);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_TRUE(medicalInteraction.getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 8);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_FALSE(medicalInteraction.getTicksBeforeDeath());
}

TEST(MedicalInteraction, CannotMoveMedbayNotRequiredNoEmergency) {
    BASIC_SETUP

    size_t minimalMedicalLevel = 5;
    bool canMove = false;
    bool isMedbayRequired = false;
    std::optional<size_t> ticksBeforeDeath;
    Injury injury = Injury::UNSPECIFIED;

    MedicalInteraction medicalInteraction = MedicalInteraction(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury);

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_FALSE(medicalInteraction.getTicksBeforeDeath());

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_FALSE(medicalInteraction.getTicksBeforeDeath());

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_FALSE(medicalInteraction.getTicksBeforeDeath());
}

TEST(MedicalInteraction, CannotMoveMedbayNotRequiredWithEmergency) {
    BASIC_SETUP

    size_t minimalMedicalLevel = 5;
    bool canMove = false;
    bool isMedbayRequired = false;
    std::optional<size_t> ticksBeforeDeath = 10;
    Injury injury = Injury::UNSPECIFIED;

    MedicalInteraction medicalInteraction = MedicalInteraction(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury);

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_TRUE(medicalInteraction.getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 10);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_TRUE(medicalInteraction.getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 9);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_FALSE(medicalInteraction.getTicksBeforeDeath());
}

TEST(MedicalInteraction, CannotMoveMedbayRequiredWithEmergency) {
    BASIC_SETUP

    size_t minimalMedicalLevel = 5;
    bool canMove = false;
    bool isMedbayRequired = true;
    std::optional<size_t> ticksBeforeDeath = 10;
    Injury injury = Injury::UNSPECIFIED;

    MedicalInteraction medicalInteraction = MedicalInteraction(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury);

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_TRUE(medicalInteraction.getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 10);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_TRUE(medicalInteraction.getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 9);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_2);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_2);
    ASSERT_TRUE(medicalInteraction.getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 8);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_4);
    ASSERT_TRUE(medicalInteraction.getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 7);
    
    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_4);
    ASSERT_FALSE(medicalInteraction.getTicksBeforeDeath());
}

TEST(MedicalInteraction, CanMoveMedbayRequiredWithEmergencyMedbayUnreachable) {
    BASIC_SETUP

    util::getRoom(room_4).value()->setRoomType(Corridor());

    size_t minimalMedicalLevel = 5;
    bool canMove = true;
    bool isMedbayRequired = true;
    std::optional<size_t> ticksBeforeDeath = 10;
    Injury injury = Injury::UNSPECIFIED;

    MedicalInteraction medicalInteraction = MedicalInteraction(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury);

    for (size_t i = 10; i > 0; i--) {
    
        ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
        ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
        ASSERT_TRUE(medicalInteraction.getTicksBeforeDeath());
        ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), i);
        
        medicalInteraction.tick();
    }

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_TRUE(medicalInteraction.getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 0);

    ASSERT_TRUE(util::getCrewMember(injured));
    
    medicalInteraction.tick();

    ASSERT_FALSE(util::getCrewMember(injured));
}

TEST(MedicalInteraction, CanMoveMedbayRequiredWithEmergencyOutsideOfShip) {
    BASIC_SETUP

    util::getRoom(room_1).value()->setRoomType(Airlock());

    size_t minimalMedicalLevel = 5;
    bool canMove = true;
    bool isMedbayRequired = true;
    std::optional<size_t> ticksBeforeDeath = 10;
    Injury injury = Injury::UNSPECIFIED;

    MedicalInteraction medicalInteraction = MedicalInteraction(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury);

    CrewMemberMovedPayload movePayload = {injured, room_1, std::nullopt};
    GameState::getInstance().getEventManager()->getCrewMemberMovedEvent().emitEvent(movePayload);
    
    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 10);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 9);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_2);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 8);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 7);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_FALSE(medicalInteraction.getTicksBeforeDeath());
}

TEST(MedicalInteraction, CannotMoveMedbayRequiredWithEmergencyOutsideOfShip) {
    BASIC_SETUP

    util::getRoom(room_1).value()->setRoomType(Airlock());

    size_t minimalMedicalLevel = 5;
    bool canMove = false;
    bool isMedbayRequired = true;
    std::optional<size_t> ticksBeforeDeath = 10;
    Injury injury = Injury::UNSPECIFIED;

    MedicalInteraction medicalInteraction = MedicalInteraction(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury);

    CrewMemberMovedPayload movePayload = {injured, room_1, std::nullopt};
    GameState::getInstance().getEventManager()->getCrewMemberMovedEvent().emitEvent(movePayload);
    
    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 10);

    medicalInteraction.tick();

    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 9);

    medicalInteraction.tick();

    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 8);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 7);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_2);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_2);
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 6);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 5);

    medicalInteraction.tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_4);
    ASSERT_FALSE(medicalInteraction.getTicksBeforeDeath());
}

TEST(MedicalInteraction, CannotMoveMedbayNotRequiredWithEmergencyOutsideOfShip) {
    BASIC_SETUP

    util::getRoom(room_1).value()->setRoomType(Airlock());

    size_t minimalMedicalLevel = 5;
    bool canMove = false;
    bool isMedbayRequired = false;
    std::optional<size_t> ticksBeforeDeath = 10;
    Injury injury = Injury::UNSPECIFIED;

    MedicalInteraction medicalInteraction = MedicalInteraction(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury);

    CrewMemberMovedPayload movePayload = {injured, room_1, std::nullopt};
    GameState::getInstance().getEventManager()->getCrewMemberMovedEvent().emitEvent(movePayload);
    
    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 10);

    medicalInteraction.tick();

    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 9);

    medicalInteraction.tick();

    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(medicalInteraction.getTicksBeforeDeath().value(), 8);

    medicalInteraction.tick();

    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getCurrentRoomId());
    ASSERT_FALSE(medicalInteraction.getTicksBeforeDeath());
}

// These tests don't test if it is correctly removed from the InteractionManager's active Interactions when added using it
