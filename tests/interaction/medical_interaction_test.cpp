#include <cstddef>
#include <gtest/gtest.h>
#include <memory>
#include <optional>
#include <string>
#include "corridor.hpp"
#include "airlock.hpp"
#include "crew_member_moved_event.hpp"
#include "crew_member_skill_updated_event.hpp"
#include "event_manager.hpp"
#include "game_state.hpp"
#include "get_crew_member.hpp"
#include "get_interaction.hpp"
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
    ASSERT_TRUE(util::getCrewMember(unusedHealer).value()->getConstInteractions().empty()); \
    auto &interactionManager = GameState::getInstance().getInteractionManager(); \


TEST(MedicalInteraction, CanMoveMedbayNotRequiredNoEmergency) {
    BASIC_SETUP

    size_t minimalMedicalLevel = 5;
    bool canMove = true;
    bool isMedbayRequired = false;
    std::optional<size_t> ticksBeforeDeath;
    Injury injury = Injury::UNSPECIFIED;

    size_t interactionId = interactionManager->addInteraction(std::make_unique<MedicalInteraction>(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury));
    ASSERT_FALSE(interactionManager->getConstActiveInteractions().contains(interactionId)); // no tick() call yet = not yet added
    interactionManager->tick();
    ASSERT_TRUE(interactionManager->getConstActiveInteractions().contains(interactionId));
    const auto &medicalInteraction = (const std::unique_ptr<MedicalInteraction>&) interactionManager->getConstActiveInteractions().at(interactionId);

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_FALSE(medicalInteraction->getTicksBeforeDeath());
    ASSERT_TRUE(medicalInteraction->isActive());

    ASSERT_TRUE(util::getCrewMember(injured).value()->getConstInteractions().contains(interactionId));
    ASSERT_TRUE(util::getCrewMember(unusedHealer).value()->getConstInteractions().empty());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_2);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_FALSE(medicalInteraction->getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getConstInteractions().size(), 1);
    ASSERT_TRUE(util::getCrewMember(injured).value()->getConstInteractions().contains(medicalInteraction->getId()));
    ASSERT_TRUE(util::getCrewMember(unusedHealer).value()->getConstInteractions().empty());
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Going to nearest Medbay; Requires level 5 medical assistance"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer));
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_FALSE(medicalInteraction->getTicksBeforeDeath());
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Going to nearest Medbay; Requires level 5 medical assistance"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer));
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_FALSE(util::getCrewMember(injured).value()->getConstInteractions().contains(interactionId));
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getConstInteraction(interactionId));
}

TEST(MedicalInteraction, CanMoveMedbayRequiredWithEmergency) {
    BASIC_SETUP

    size_t minimalMedicalLevel = 5;
    bool canMove = true;
    bool isMedbayRequired = true;
    std::optional<size_t> ticksBeforeDeath = 10;
    Injury injury = Injury::UNSPECIFIED;

    size_t interactionId = interactionManager->addInteraction(std::make_unique<MedicalInteraction>(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury));
    interactionManager->tick();
    const auto &medicalInteraction = (const std::unique_ptr<MedicalInteraction>&) interactionManager->getConstActiveInteractions().at(interactionId);

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_TRUE(medicalInteraction->getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 10);
    ASSERT_TRUE(medicalInteraction->isActive());
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Going to nearest Medbay; Requires level 5 medical assistance"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer));
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_2);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_TRUE(medicalInteraction->getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 9);
    ASSERT_TRUE(medicalInteraction->isActive());
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Going to nearest Medbay; Requires level 5 medical assistance"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer));
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_TRUE(medicalInteraction->getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 8);
    ASSERT_TRUE(medicalInteraction->isActive());
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Going to nearest Medbay; Requires level 5 medical assistance"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer));
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_FALSE(util::getCrewMember(injured).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getConstInteraction(interactionId));
}

TEST(MedicalInteraction, CannotMoveMedbayNotRequiredNoEmergency) {
    BASIC_SETUP

    size_t minimalMedicalLevel = 5;
    bool canMove = false;
    bool isMedbayRequired = false;
    std::optional<size_t> ticksBeforeDeath;
    Injury injury = Injury::UNSPECIFIED;

    size_t interactionId = interactionManager->addInteraction(std::make_unique<MedicalInteraction>(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury));
    interactionManager->tick();
    const auto &medicalInteraction = (const std::unique_ptr<MedicalInteraction>&) interactionManager->getConstActiveInteractions().at(interactionId);

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_FALSE(medicalInteraction->getTicksBeforeDeath());
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Unable to move, awaiting help; Requires level 5 medical assistance"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer));
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_FALSE(medicalInteraction->getTicksBeforeDeath());
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Unable to move, awaiting help; Requires level 5 medical assistance"
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer).value(),
        std::string("On the way to heal Crew Member #" + std::to_string(injured)).c_str()
    );
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_FALSE(util::getCrewMember(injured).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getConstInteraction(interactionId));
}

TEST(MedicalInteraction, CannotMoveMedbayNotRequiredWithEmergency) {
    BASIC_SETUP

    size_t minimalMedicalLevel = 5;
    bool canMove = false;
    bool isMedbayRequired = false;
    std::optional<size_t> ticksBeforeDeath = 10;
    Injury injury = Injury::UNSPECIFIED;

    size_t interactionId = interactionManager->addInteraction(std::make_unique<MedicalInteraction>(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury));
    interactionManager->tick();
    const auto &medicalInteraction = (const std::unique_ptr<MedicalInteraction>&) interactionManager->getConstActiveInteractions().at(interactionId);

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_TRUE(medicalInteraction->getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 10);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Unable to move, awaiting help; Requires level 5 medical assistance"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer));
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_TRUE(medicalInteraction->getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 9);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Unable to move, awaiting help; Requires level 5 medical assistance"
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer).value(),
        std::string("On the way to heal Crew Member #" + std::to_string(injured)).c_str()
    );
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_FALSE(util::getCrewMember(injured).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getConstInteraction(interactionId));
}

TEST(MedicalInteraction, CannotMoveMedbayRequiredWithEmergency) {
    BASIC_SETUP

    size_t minimalMedicalLevel = 5;
    bool canMove = false;
    bool isMedbayRequired = true;
    std::optional<size_t> ticksBeforeDeath = 10;
    Injury injury = Injury::UNSPECIFIED;

    size_t interactionId = interactionManager->addInteraction(std::make_unique<MedicalInteraction>(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury));
    interactionManager->tick();
    const auto &medicalInteraction = (const std::unique_ptr<MedicalInteraction>&) interactionManager->getConstActiveInteractions().at(interactionId);

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_TRUE(medicalInteraction->getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 10);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Unable to move, awaiting help; Requires level 5 medical assistance"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer));
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_TRUE(medicalInteraction->getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 9);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Unable to move, awaiting help; Requires level 5 medical assistance"
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer).value(),
        std::string("On the way to heal Crew Member #" + std::to_string(injured)).c_str()
    );
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_2);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_2);
    ASSERT_TRUE(medicalInteraction->getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 8);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        std::string("Getting carried by Crew Member #" + std::to_string(unusedHealer) + " to nearest Medbay; Requires level 5 medical assistance").c_str()
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer).value(),
        std::string("Carrying Crew Member #" + std::to_string(injured) + " to nearest Medbay").c_str()
    );
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_4);
    ASSERT_TRUE(medicalInteraction->getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 7);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        std::string("Getting carried by Crew Member #" + std::to_string(unusedHealer) + " to nearest Medbay; Requires level 5 medical assistance").c_str()
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer).value(),
        std::string("Carrying Crew Member #" + std::to_string(injured) + " to nearest Medbay").c_str()
    );
    ASSERT_TRUE(medicalInteraction->isActive());
    
    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_4);
    ASSERT_FALSE(util::getCrewMember(injured).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getConstInteraction(interactionId));
}

TEST(MedicalInteraction, CanMoveMedbayRequiredWithEmergencyMedbayUnreachable) {
    BASIC_SETUP

    util::getRoom(room_4).value()->setRoomType(Corridor());

    size_t minimalMedicalLevel = 5;
    bool canMove = true;
    bool isMedbayRequired = true;
    std::optional<size_t> ticksBeforeDeath = 10;
    Injury injury = Injury::UNSPECIFIED;

    size_t interactionId = interactionManager->addInteraction(std::make_unique<MedicalInteraction>(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury));
    interactionManager->tick();
    const auto &medicalInteraction = (const std::unique_ptr<MedicalInteraction>&) interactionManager->getConstActiveInteractions().at(interactionId);

    for (size_t i = 10; i > 0; i--) {
    
        ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
        ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
        ASSERT_TRUE(medicalInteraction->getTicksBeforeDeath());
        ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), i);
        ASSERT_STREQ(
            util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
            "Going to nearest Medbay; Requires level 5 medical assistance"
        );
        ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer));
        ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getConstInteractions().contains(interactionId));
        ASSERT_TRUE(medicalInteraction->isActive());
        
        interactionManager->tick();
    }

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_TRUE(medicalInteraction->getTicksBeforeDeath());
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 0);

    ASSERT_TRUE(util::getCrewMember(injured));
    
    interactionManager->tick();

    ASSERT_FALSE(util::getCrewMember(injured));
    ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getConstInteraction(interactionId));
}

TEST(MedicalInteraction, CanMoveMedbayRequiredWithEmergencyOutsideOfShip) {
    BASIC_SETUP

    util::getRoom(room_1).value()->setRoomType(Airlock());

    size_t minimalMedicalLevel = 5;
    bool canMove = true;
    bool isMedbayRequired = true;
    std::optional<size_t> ticksBeforeDeath = 10;
    Injury injury = Injury::UNSPECIFIED;

    size_t interactionId = interactionManager->addInteraction(std::make_unique<MedicalInteraction>(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury));
    interactionManager->tick();
    const auto &medicalInteraction = (const std::unique_ptr<MedicalInteraction>&) interactionManager->getConstActiveInteractions().at(interactionId);

    CrewMemberMovedPayload movePayload = {injured, room_1, std::nullopt};
    GameState::getInstance().getEventManager()->getCrewMemberMovedEvent().emitEvent(movePayload);
    
    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 10);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Going to nearest Medbay; Requires level 5 medical assistance"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer));
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 9);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Going to nearest Medbay; Requires level 5 medical assistance"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer));
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_2);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 8);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Going to nearest Medbay; Requires level 5 medical assistance"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer));
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 7);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Going to nearest Medbay; Requires level 5 medical assistance"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer));
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_FALSE(util::getCrewMember(injured).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getConstInteraction(interactionId));
}

TEST(MedicalInteraction, CannotMoveMedbayRequiredWithEmergencyOutsideOfShip) {
    BASIC_SETUP

    util::getRoom(room_1).value()->setRoomType(Airlock());

    size_t minimalMedicalLevel = 5;
    bool canMove = false;
    bool isMedbayRequired = true;
    std::optional<size_t> ticksBeforeDeath = 10;
    Injury injury = Injury::UNSPECIFIED;

    size_t interactionId = interactionManager->addInteraction(std::make_unique<MedicalInteraction>(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury));
    interactionManager->tick();
    const auto &medicalInteraction = (const std::unique_ptr<MedicalInteraction>&) interactionManager->getConstActiveInteractions().at(interactionId);

    CrewMemberMovedPayload movePayload = {injured, room_1, std::nullopt};
    GameState::getInstance().getEventManager()->getCrewMemberMovedEvent().emitEvent(movePayload);
    
    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 10);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Unable to move, awaiting help; Requires level 5 medical assistance"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer));
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 9);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Unable to move, awaiting help; Requires level 5 medical assistance"
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer).value(),
        std::string("On the way to heal Crew Member #" + std::to_string(injured)).c_str()
    );
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 8);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Unable to move, awaiting help; Requires level 5 medical assistance"
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer).value(),
        std::string("On the way to heal Crew Member #" + std::to_string(injured)).c_str()
    );
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 7);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        std::string("Getting carried by Crew Member #" + std::to_string(unusedHealer) + " to nearest Medbay; Requires level 5 medical assistance").c_str()
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer).value(),
        std::string("Carrying Crew Member #" + std::to_string(injured) + " to nearest Medbay").c_str()
    );
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_2);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_2);
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 6);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        std::string("Getting carried by Crew Member #" + std::to_string(unusedHealer) + " to nearest Medbay; Requires level 5 medical assistance").c_str()
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer).value(),
        std::string("Carrying Crew Member #" + std::to_string(injured) + " to nearest Medbay").c_str()
    );
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 5);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        std::string("Getting carried by Crew Member #" + std::to_string(unusedHealer) + " to nearest Medbay; Requires level 5 medical assistance").c_str()
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer).value(),
        std::string("Carrying Crew Member #" + std::to_string(injured) + " to nearest Medbay").c_str()
    );
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_DOUBLE_EQ(util::getCrewMember(injured).value()->getCurrentRoomId().value(), room_4);
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_4);
    ASSERT_FALSE(util::getCrewMember(injured).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getConstInteraction(interactionId));
}

TEST(MedicalInteraction, CannotMoveMedbayNotRequiredWithEmergencyOutsideOfShip) {
    BASIC_SETUP

    util::getRoom(room_1).value()->setRoomType(Airlock());

    size_t minimalMedicalLevel = 5;
    bool canMove = false;
    bool isMedbayRequired = false;
    std::optional<size_t> ticksBeforeDeath = 10;
    Injury injury = Injury::UNSPECIFIED;

    size_t interactionId = interactionManager->addInteraction(std::make_unique<MedicalInteraction>(injured, minimalMedicalLevel, canMove, isMedbayRequired, ticksBeforeDeath, injury));
    interactionManager->tick();
    const auto &medicalInteraction = (const std::unique_ptr<MedicalInteraction>&) interactionManager->getConstActiveInteractions().at(interactionId);

    CrewMemberMovedPayload movePayload = {injured, room_1, std::nullopt};
    GameState::getInstance().getEventManager()->getCrewMemberMovedEvent().emitEvent(movePayload);
    
    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_3);
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 10);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Unable to move, awaiting help; Requires level 5 medical assistance"
    );
    ASSERT_FALSE(util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer));
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(util::getCrewMember(unusedHealer).value()->getCurrentRoomId().value(), room_1);
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 9);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Unable to move, awaiting help; Requires level 5 medical assistance"
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer).value(),
        std::string("On the way to heal Crew Member #" + std::to_string(injured)).c_str()
    );
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(medicalInteraction->getTicksBeforeDeath().value(), 8);
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(injured).value(),
        "Unable to move, awaiting help; Requires level 5 medical assistance"
    );
    ASSERT_STREQ(
        util::getConstInteraction(interactionId).value()->getCrewMemberStatus(unusedHealer).value(),
        std::string("On the way to heal Crew Member #" + std::to_string(injured)).c_str()
    );
    ASSERT_TRUE(medicalInteraction->isActive());

    interactionManager->tick();

    ASSERT_FALSE(util::getCrewMember(injured).value()->getCurrentRoomId());
    ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getCurrentRoomId());
    ASSERT_FALSE(util::getCrewMember(injured).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getCrewMember(unusedHealer).value()->getConstInteractions().contains(interactionId));
    ASSERT_FALSE(util::getConstInteraction(interactionId));
}
