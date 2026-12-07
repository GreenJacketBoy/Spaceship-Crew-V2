#include <cstddef>
#include <gtest/gtest.h>
#include <memory>
#include <optional>
#include <qhashfunctions.h>
#include <qlist.h>
#include <qvariant.h>
#include <string>
#include <utility>
#include <vector>
#include "create_crew_member_event.hpp"
#include "create_room_event.hpp"
#include "crew_member.hpp"
#include "crew_member_deleted_event.hpp"
#include "crew_member_moved_event.hpp"
#include "game_state.hpp"
#include "get_crew_member.hpp"
#include "get_room.hpp"
#include "q_variant_special_type.hpp"
#include "room.hpp"
#include "room_add_adjacent_room_event.hpp"
#include "room_type.hpp"
#include "selected_entities_map.hpp"
#include "skill.hpp"
#include "space_ship.hpp"

class TestRoomSubscriber : public CreateRoomSubscriber {
public:
    void handleRoomCreated(size_t &payload) override { this->receivedRoomId = payload; }
    auto &getReceivedRoomId() { return this->receivedRoomId; }
private:
    std::optional<size_t> receivedRoomId;
};

TEST(EventManager, CreateRoomEvent) {

    GameState &gameState = GameState::getInstance();
    TestRoomSubscriber testSubscriber;
    gameState.getEventManager().get()->getCreateRoomEvent().subscribe(testSubscriber);

    EXPECT_FALSE(testSubscriber.getReceivedRoomId().has_value());
    EXPECT_TRUE(gameState.getSpaceShip().get()->has_value());

    auto movedRoom1 = std::unique_ptr<Room>(new Room("Room 1", 1, 1, 1, RoomTypeEnum::CORRIDOR, {}));
    auto room1Id = movedRoom1->getId();
    auto movedRoom2 = std::unique_ptr<Room>(new Room("Room 2", 1, 1, 1, RoomTypeEnum::CORRIDOR, {}));
    auto room2Id = movedRoom2->getId();
    auto movedRoom3 = std::unique_ptr<Room>(new Room("Room 3", 1, 1, 1, RoomTypeEnum::CORRIDOR, {}));
    auto room3Id = movedRoom3->getId();

    gameState.getSpaceShip().get()->value().getRoomMap().insert({room1Id, std::move(movedRoom1)});
    gameState.getSpaceShip().get()->value().getRoomMap().insert({room2Id, std::move(movedRoom2)});
    gameState.getSpaceShip().get()->value().getRoomMap().insert({room3Id, std::move(movedRoom3)});

    EXPECT_DOUBLE_EQ(gameState.getSpaceShip().get()->value().getRoomMap().at(room1Id)->getId(), room1Id);
    EXPECT_DOUBLE_EQ(gameState.getSpaceShip().get()->value().getRoomMap().at(room2Id)->getId(), room2Id);
    EXPECT_DOUBLE_EQ(gameState.getSpaceShip().get()->value().getRoomMap().at(room3Id)->getId(), room3Id);
    
    size_t amountOfRooms = gameState.getSpaceShip().get()->value().getRoomMap().size();

    auto list = QList<size_t>({ room1Id, room2Id });
    gameState.getEventManager().get()->getCreateRoomEvent().createRoom(
        QString("Medbay Test"),
        "1",
        "18000",
        "50000000",
        RoomTypeEnum::MEDBAY,
        &list
    );

    EXPECT_TRUE(testSubscriber.getReceivedRoomId().has_value());
    EXPECT_DOUBLE_EQ(
        gameState.getSpaceShip().get()->value().getRoomMap().size(),
        amountOfRooms + 1
    );
    EXPECT_DOUBLE_EQ(
        gameState.getSpaceShip().get()->value().getRoomMap().at(testSubscriber.getReceivedRoomId().value())->getId(),
        testSubscriber.getReceivedRoomId().value()
    );

    Room *room = gameState.getSpaceShip().get()->value().getRoomMap().at(testSubscriber.getReceivedRoomId().value()).get();
    EXPECT_STREQ(room->getName().c_str(), "Medbay Test");
    EXPECT_DOUBLE_EQ(room->getCrewCapacity(), 1);
    EXPECT_DOUBLE_EQ(room->getStorageCapacity(), 18000);
    EXPECT_DOUBLE_EQ(room->getSize(), 50000000);
    EXPECT_EQ(room->getType(), RoomTypeEnum::MEDBAY);
    EXPECT_DOUBLE_EQ(room->getAdjacentRooms().size(), 2);
    EXPECT_TRUE(room->getAdjacentRooms().contains(room1Id));
    EXPECT_TRUE(gameState.getSpaceShip().get()->value().getRoomMap().at(room1Id).get()->getAdjacentRooms().contains(room->getId()));
    EXPECT_TRUE(room->getAdjacentRooms().contains(room2Id));
    EXPECT_TRUE(gameState.getSpaceShip().get()->value().getRoomMap().at(room2Id).get()->getAdjacentRooms().contains(room->getId()));
    EXPECT_FALSE(room->getAdjacentRooms().contains(room3Id));
    EXPECT_FALSE(gameState.getSpaceShip().get()->value().getRoomMap().at(room3Id).get()->getAdjacentRooms().contains(room->getId()));
}

class TestCrewMemberSubscriber : public CreateCrewMemberSubscriber {
public:
    void handleCrewMemberCreated(size_t &payload) override { this->receivedCrewMemberId = payload; }
    auto &getReceivedCrewMemberId() { return this->receivedCrewMemberId; }
private:
    std::optional<size_t> receivedCrewMemberId;
};

TEST(EventManager, CreateCrewmemberEvent) {

    GameState &gameState = GameState::getInstance();
    TestCrewMemberSubscriber testSubscriber;
    gameState.getEventManager().get()->getCreateCrewMemberEvent().subscribe(testSubscriber);

    EXPECT_FALSE(testSubscriber.getReceivedCrewMemberId().has_value());
    EXPECT_TRUE(gameState.getSpaceShip().get()->has_value());
    size_t amountOfCrewMembers = gameState.getSpaceShip().get()->value().getCrewMap().size();

    auto list = QList<Skill>({
        {SkillType::ENGINEERING, 1},
        {SkillType::PILOTING, 10},
    });
    gameState.getEventManager().get()->getCreateCrewMemberEvent().createCrewMember(
        QString("Johny Test"), // Lol
        "Lab rat",
        std::nullopt, // TODO: test current Room
        &list // TODO: test skills
    );

    EXPECT_TRUE(testSubscriber.getReceivedCrewMemberId().has_value());
    EXPECT_DOUBLE_EQ(
        gameState.getSpaceShip().get()->value().getCrewMap().size(),
        amountOfCrewMembers + 1
    );
    EXPECT_DOUBLE_EQ(
        gameState.getSpaceShip().get()->value().getCrewMap().at(testSubscriber.getReceivedCrewMemberId().value())->getId(),
        testSubscriber.getReceivedCrewMemberId().value()
    );

    CrewMember *crewMember = gameState.getSpaceShip().get()->value().getCrewMap().at(testSubscriber.getReceivedCrewMemberId().value()).get();
    EXPECT_STREQ(crewMember->getName().c_str(), "Johny Test");
    EXPECT_STREQ(crewMember->getTitle().c_str(), "Lab rat");
    EXPECT_DOUBLE_EQ(crewMember->getSkills().size(), 2);
    EXPECT_DOUBLE_EQ(crewMember->getSkills().at(SkillType::ENGINEERING), 1);
    EXPECT_DOUBLE_EQ(crewMember->getSkills().at(SkillType::PILOTING), 10);
}

TEST(EventManager, CrewMemberMovedEvent) {

    GameState &gameState = GameState::getInstance();
    auto &spaceShip = gameState.getSpaceShip().get()->value();
    
    auto movedCrewMember = std::unique_ptr<CrewMember>(new CrewMember("James", "Pilot", {}));
    size_t crewMemberId = movedCrewMember->getId();
    auto movedRoom1 = std::unique_ptr<Room>(new Room("Room 1", 1, 1, 1, RoomTypeEnum::CORRIDOR, {}));
    size_t room1Id = movedRoom1->getId();
    auto movedRoom2 = std::unique_ptr<Room>(new Room("Room 2", 1, 1, 1, RoomTypeEnum::CORRIDOR, {}));
    size_t room2Id = movedRoom2->getId();

    spaceShip.getRoomMap().insert({movedRoom1->getId(), std::move(movedRoom1)});
    spaceShip.getRoomMap().insert({movedRoom2->getId(), std::move(movedRoom2)});
    spaceShip.getCrewMap().insert({movedCrewMember->getId(), std::move(movedCrewMember)});

    auto crewMember = util::getCrewMember(crewMemberId).value();
    auto room1 = util::getRoom(room1Id).value();
    auto room2 = util::getRoom(room2Id).value();

    EXPECT_FALSE(crewMember->getAssociatedRooms().getCurrentRoom().has_value());
    EXPECT_DOUBLE_EQ(room1->getCrewMembersInRoom().size(), 0);
    EXPECT_DOUBLE_EQ(room2->getCrewMembersInRoom().size(), 0);

    CrewMemberMovedPayload payload = {
        crewMember->getId(),
        std::nullopt,
        std::nullopt,
    };
    // Nothing happens
    gameState.getEventManager().get()->getCrewMemberMovedEvent().emitEvent(payload);
    EXPECT_FALSE(crewMember->getAssociatedRooms().getCurrentRoom().has_value());
    EXPECT_DOUBLE_EQ(room1->getCrewMembersInRoom().size(), 0);
    EXPECT_DOUBLE_EQ(room2->getCrewMembersInRoom().size(), 0);

    payload = {
        crewMember->getId(),
        room1->getId(),
        std::nullopt,
    };
    // Nothing happens
    gameState.getEventManager().get()->getCrewMemberMovedEvent().emitEvent(payload);
    EXPECT_FALSE(crewMember->getAssociatedRooms().getCurrentRoom().has_value());
    EXPECT_DOUBLE_EQ(room1->getCrewMembersInRoom().size(), 0);
    EXPECT_DOUBLE_EQ(room2->getCrewMembersInRoom().size(), 0);

    payload = {
        crewMember->getId(),
        std::nullopt,
        room1->getId(),
    };
    // CrewMember is in Room1
    gameState.getEventManager().get()->getCrewMemberMovedEvent().emitEvent(payload);
    EXPECT_TRUE(crewMember->getAssociatedRooms().getCurrentRoom().has_value());
    EXPECT_DOUBLE_EQ(crewMember->getAssociatedRooms().getCurrentRoom().value(),  room1->getId());
    EXPECT_DOUBLE_EQ(room1->getCrewMembersInRoom().size(), 1);
    EXPECT_TRUE(room1->getCrewMembersInRoom().contains(crewMember->getId()));
    EXPECT_DOUBLE_EQ(room2->getCrewMembersInRoom().size(), 0);

    payload = {
        crewMember->getId(),
        room1->getId(),
        room2->getId(),
    };
    // CrewMember is in Room2 and was in Room1
    gameState.getEventManager().get()->getCrewMemberMovedEvent().emitEvent(payload);
    EXPECT_TRUE(crewMember->getAssociatedRooms().getCurrentRoom().has_value());
    EXPECT_DOUBLE_EQ(crewMember->getAssociatedRooms().getCurrentRoom().value(),  room2->getId());
    EXPECT_DOUBLE_EQ(room1->getCrewMembersInRoom().size(), 0);
    EXPECT_DOUBLE_EQ(room2->getCrewMembersInRoom().size(), 1);
    EXPECT_TRUE(room2->getCrewMembersInRoom().contains(crewMember->getId()));

    payload = {
        crewMember->getId(),
        std::nullopt,
        room1->getId(),
    };
    // CrewMember is in Room1 but it's not specified it was in Room2 before (should not happen, but good to know it can)
    gameState.getEventManager().get()->getCrewMemberMovedEvent().emitEvent(payload);
    EXPECT_TRUE(crewMember->getAssociatedRooms().getCurrentRoom().has_value());
    EXPECT_DOUBLE_EQ(crewMember->getAssociatedRooms().getCurrentRoom().value(),  room1->getId());
    EXPECT_DOUBLE_EQ(room1->getCrewMembersInRoom().size(), 1);
    EXPECT_TRUE(room1->getCrewMembersInRoom().contains(crewMember->getId()));
    EXPECT_DOUBLE_EQ(room2->getCrewMembersInRoom().size(), 1);
    EXPECT_TRUE(room2->getCrewMembersInRoom().contains(crewMember->getId()));


    payload = {
        crewMember->getId(),
        room1->getId(),
        std::nullopt,
    };
    // CrewMember back to no Room from being in Room1
    gameState.getEventManager().get()->getCrewMemberMovedEvent().emitEvent(payload);
    EXPECT_FALSE(crewMember->getAssociatedRooms().getCurrentRoom().has_value());
    EXPECT_DOUBLE_EQ(room1->getCrewMembersInRoom().size(), 0);
    // still in from the test before, this is normal
    EXPECT_DOUBLE_EQ(room2->getCrewMembersInRoom().size(), 1);
    EXPECT_TRUE(room2->getCrewMembersInRoom().contains(crewMember->getId()));
}

TEST(EventManager, InfoRoomDetailsMap) {

    GameState &gameState = GameState::getInstance();
    gameState.triggerSubscriptions();
    auto &spaceShip = gameState.getSpaceShip().get()->value();

    auto infoRoomMap = gameState.getInfoRoomDetailsMap().get();
 
    auto movedCrewMember = std::unique_ptr<CrewMember>(new CrewMember("James", "Pilot", {}));
    size_t crewMemberId = movedCrewMember->getId();
    auto movedRoom1 = std::unique_ptr<Room>(new Room("Room 1", 1, 1, 1, RoomTypeEnum::CORRIDOR, {}));
    size_t room1Id = movedRoom1->getId();
    auto movedRoom2 = std::unique_ptr<Room>(new Room("Room 2", 1, 1, 1, RoomTypeEnum::CORRIDOR, {}));
    size_t room2Id = movedRoom2->getId();

    spaceShip.getRoomMap().insert({movedRoom1->getId(), std::move(movedRoom1)});
    spaceShip.getRoomMap().insert({movedRoom2->getId(), std::move(movedRoom2)});
    spaceShip.getCrewMap().insert({movedCrewMember->getId(), std::move(movedCrewMember)});

    auto crewMember = util::getCrewMember(crewMemberId).value();
    auto room1 = util::getRoom(room1Id).value();
    auto room2 = util::getRoom(room2Id).value();

    EXPECT_DOUBLE_EQ(infoRoomMap->size(), 7);
    EXPECT_TRUE(infoRoomMap->contains("id"));
    EXPECT_TRUE(infoRoomMap->contains("name"));
    EXPECT_TRUE(infoRoomMap->contains("crewCapacity"));
    EXPECT_TRUE(infoRoomMap->contains("currentCrewAmount"));
    EXPECT_TRUE(infoRoomMap->contains("storageCapacity"));
    EXPECT_TRUE(infoRoomMap->contains("size"));
    EXPECT_TRUE(infoRoomMap->contains("type"));

    EXPECT_EQ(infoRoomMap->value("id"), QVariant());
    EXPECT_EQ(infoRoomMap->value("name"), QVariant());
    EXPECT_EQ(infoRoomMap->value("crewCapacity"), QVariant());
    EXPECT_EQ(infoRoomMap->value("currentCrewAmount"), QVariant());
    EXPECT_EQ(infoRoomMap->value("storageCapacity"), QVariant());
    EXPECT_EQ(infoRoomMap->value("size"), QVariant());
    EXPECT_EQ(infoRoomMap->value("type"), QVariant());

    // select room 1
    gameState.getEventManager()->getRoomSelectedEvent().emitEvent(room1Id);

    EXPECT_DOUBLE_EQ(infoRoomMap->size(), 7);
    EXPECT_TRUE(infoRoomMap->contains("id"));
    EXPECT_TRUE(infoRoomMap->contains("name"));
    EXPECT_TRUE(infoRoomMap->contains("crewCapacity"));
    EXPECT_TRUE(infoRoomMap->contains("currentCrewAmount"));
    EXPECT_TRUE(infoRoomMap->contains("storageCapacity"));
    EXPECT_TRUE(infoRoomMap->contains("size"));
    EXPECT_TRUE(infoRoomMap->contains("type"));

    EXPECT_DOUBLE_EQ(*static_cast<const size_t *>(infoRoomMap->value("id").constData()), room1Id);
    EXPECT_STREQ(infoRoomMap->value("name").toString().toStdString().c_str(), room1->getName().c_str());
    EXPECT_EQ(infoRoomMap->value("crewCapacity"), util::qVariantSizeT(room1->getCrewCapacity()));
    EXPECT_EQ(infoRoomMap->value("currentCrewAmount"), util::qVariantSizeT(room1->getCrewMembersInRoom().size()));
    EXPECT_EQ(infoRoomMap->value("storageCapacity"), util::qVariantSizeT(room1->getStorageCapacity()));
    EXPECT_EQ(infoRoomMap->value("size"), util::qVariantSizeT(room1->getSize()));
    EXPECT_STREQ(infoRoomMap->value("type").toString().toStdString().c_str(), room1->getTypeName());

    // select room 2
    gameState.getEventManager()->getRoomSelectedEvent().emitEvent(room2Id);

    EXPECT_DOUBLE_EQ(infoRoomMap->size(), 7);
    EXPECT_TRUE(infoRoomMap->contains("id"));
    EXPECT_TRUE(infoRoomMap->contains("name"));
    EXPECT_TRUE(infoRoomMap->contains("crewCapacity"));
    EXPECT_TRUE(infoRoomMap->contains("currentCrewAmount"));
    EXPECT_TRUE(infoRoomMap->contains("storageCapacity"));
    EXPECT_TRUE(infoRoomMap->contains("size"));
    EXPECT_TRUE(infoRoomMap->contains("type"));

    EXPECT_DOUBLE_EQ(*static_cast<const size_t *>(infoRoomMap->value("id").constData()), room2Id);
    EXPECT_STREQ(infoRoomMap->value("name").toString().toStdString().c_str(), room2->getName().c_str());
    EXPECT_EQ(infoRoomMap->value("crewCapacity"), util::qVariantSizeT(room2->getCrewCapacity()));
    EXPECT_EQ(infoRoomMap->value("currentCrewAmount"), util::qVariantSizeT(room2->getCrewMembersInRoom().size()));
    EXPECT_EQ(infoRoomMap->value("storageCapacity"), util::qVariantSizeT(room2->getStorageCapacity()));
    EXPECT_EQ(infoRoomMap->value("size"), util::qVariantSizeT(room2->getSize()));
    EXPECT_STREQ(infoRoomMap->value("type").toString().toStdString().c_str(), room2->getTypeName());
}

TEST(EventManager, SelectedEntities) {

    GameState &gameState = GameState::getInstance();
    gameState.triggerSubscriptions();

    auto selectedEntitiesMap = gameState.getSelectedEntitiesMap().get();
    auto &roomSelected = gameState.getEventManager()->getRoomSelectedEvent();
    auto &crewMemberSelected = gameState.getEventManager()->getCrewMemberSelectedEvent();
 
    EXPECT_EQ(selectedEntitiesMap->value(LAST_SELECTED), QVariant(SelectedEntity::NONE));
    roomSelected.selectRoom(-1); // Doesn't check wether the room exists
    EXPECT_EQ(selectedEntitiesMap->value(LAST_SELECTED), QVariant(SelectedEntity::ROOM));
    crewMemberSelected.selectCrewMember(-1);
    EXPECT_EQ(selectedEntitiesMap->value(LAST_SELECTED), QVariant(SelectedEntity::CREW_MEMBER));
    roomSelected.selectRoom(-1); // unselects the room because it's already selected
    EXPECT_EQ(selectedEntitiesMap->value(LAST_SELECTED), QVariant(SelectedEntity::CREW_MEMBER));
}

TEST(EventManager, InfoCrewMembersDetailsMap) {

    GameState &gameState = GameState::getInstance();
    gameState.triggerSubscriptions();
    auto &spaceShip = gameState.getSpaceShip().get()->value();

    auto infoMap = gameState.getInfoCrewMemberDetailsMap().get();
 
    auto movedCrewMember1 = std::unique_ptr<CrewMember>(new CrewMember("James", "Pilot", {}));
    size_t crewMemberId1 = movedCrewMember1->getId();
    auto movedCrewMember2 = std::unique_ptr<CrewMember>(new CrewMember("Karl", "Engineer", {}));
    size_t crewMemberId2 = movedCrewMember2->getId();
    auto movedRoom1 = std::unique_ptr<Room>(new Room("Room 1", 1, 1, 1, RoomTypeEnum::CORRIDOR, {}));
    size_t room1Id = movedRoom1->getId();
    auto movedRoom2 = std::unique_ptr<Room>(new Room("Room 2", 1, 1, 1, RoomTypeEnum::CORRIDOR, {}));
    size_t room2Id = movedRoom2->getId();

    spaceShip.getRoomMap().insert({movedRoom1->getId(), std::move(movedRoom1)});
    spaceShip.getRoomMap().insert({movedRoom2->getId(), std::move(movedRoom2)});
    spaceShip.getCrewMap().insert({movedCrewMember1->getId(), std::move(movedCrewMember1)});
    spaceShip.getCrewMap().insert({movedCrewMember2->getId(), std::move(movedCrewMember2)});

    auto crewMember1 = util::getCrewMember(crewMemberId1).value();
    auto crewMember2 = util::getCrewMember(crewMemberId2).value();
    auto room1 = util::getRoom(room1Id).value();
    auto room2 = util::getRoom(room2Id).value();

    EXPECT_DOUBLE_EQ(infoMap->size(), 4);
    EXPECT_TRUE(infoMap->contains("id"));
    EXPECT_TRUE(infoMap->contains("name"));
    EXPECT_TRUE(infoMap->contains("title"));
    EXPECT_TRUE(infoMap->contains("currentRoom"));

    EXPECT_EQ(infoMap->value("id"), QVariant());
    EXPECT_EQ(infoMap->value("name"), QVariant());
    EXPECT_EQ(infoMap->value("title"), QVariant());
    EXPECT_EQ(infoMap->value("currentRoom"), QVariant());

    // select crew member 1
    gameState.getEventManager()->getCrewMemberSelectedEvent().emitEvent(crewMemberId1);

    EXPECT_DOUBLE_EQ(infoMap->size(), 4);
    EXPECT_TRUE(infoMap->contains("id"));
    EXPECT_TRUE(infoMap->contains("name"));
    EXPECT_TRUE(infoMap->contains("title"));
    EXPECT_TRUE(infoMap->contains("currentRoom"));

    EXPECT_DOUBLE_EQ(*static_cast<const size_t *>(infoMap->value("id").constData()), crewMemberId1);
    EXPECT_STREQ(infoMap->value("name").toString().toStdString().c_str(), "James");
    EXPECT_STREQ(infoMap->value("title").toString().toStdString().c_str(), "Pilot");
    EXPECT_STREQ(infoMap->value("currentRoom").toString().toStdString().c_str(), "Not in a room");

    CrewMemberMovedPayload payload = {
        crewMemberId1,
        std::nullopt,
        room1Id,
    };
    // move crew member 1 to room 1
    gameState.getEventManager()->getCrewMemberMovedEvent().emitEvent(payload);
    EXPECT_STREQ(infoMap->value("currentRoom").toString().toStdString().c_str(), std::format("#{} Room 1 (Corridor)", room1Id).c_str());

    payload = {
        crewMemberId1,
        room1Id,
        room2Id,
    };
    // move crew member 1 to room 2
    gameState.getEventManager()->getCrewMemberMovedEvent().emitEvent(payload);
    EXPECT_STREQ(infoMap->value("currentRoom").toString().toStdString().c_str(), std::format("#{} Room 2 (Corridor)", room2Id).c_str());

    payload = {
        crewMemberId1,
        room2Id,
        std::nullopt,
    };
    // move crew member 1 to no room
    gameState.getEventManager()->getCrewMemberMovedEvent().emitEvent(payload);
    EXPECT_STREQ(infoMap->value("currentRoom").toString().toStdString().c_str(), "Not in a room");

    payload = {
        crewMemberId2,
        std::nullopt,
        room1Id,
    };
    // move crew member 2 to room 1
    gameState.getEventManager()->getCrewMemberMovedEvent().emitEvent(payload);
    // select crew member 2
    gameState.getEventManager()->getCrewMemberSelectedEvent().emitEvent(crewMemberId2);
    
    EXPECT_DOUBLE_EQ(infoMap->size(), 4);
    EXPECT_TRUE(infoMap->contains("id"));
    EXPECT_TRUE(infoMap->contains("name"));
    EXPECT_TRUE(infoMap->contains("title"));
    EXPECT_TRUE(infoMap->contains("currentRoom"));

    EXPECT_DOUBLE_EQ(*static_cast<const size_t *>(infoMap->value("id").constData()), crewMemberId2);
    EXPECT_STREQ(infoMap->value("name").toString().toStdString().c_str(), "Karl");
    EXPECT_STREQ(infoMap->value("title").toString().toStdString().c_str(), "Engineer");
    EXPECT_STREQ(infoMap->value("currentRoom").toString().toStdString().c_str(), std::format("#{} Room 1 (Corridor)", room1Id).c_str());

    payload = {
        crewMemberId1,
        room2Id,
        room2Id,
    };
    // move crew member 1 to room 2 (yes crew member **1**)
    gameState.getEventManager()->getCrewMemberMovedEvent().emitEvent(payload);
    EXPECT_STREQ(infoMap->value("currentRoom").toString().toStdString().c_str(), std::format("#{} Room 1 (Corridor)", room1Id).c_str());

    const char titleString[] = "Not Engineer";
    CrewMemberTitleUpdatedPayload titlePayload = {
        crewMemberId2,
        titleString,
    };
    gameState.getEventManager()->getCrewMemberTitleUpdatedEvent().emitEvent(titlePayload);
    EXPECT_STREQ(infoMap->value("name").toString().toStdString().c_str(), "Karl");
    EXPECT_STREQ(infoMap->value("title").toString().toStdString().c_str(), "Not Engineer");

    const char nameString[] = "Not Karl";
    CrewMemberNameUpdatedPayload namePayload = {
        crewMemberId2,
        nameString,
    };
    gameState.getEventManager()->getCrewMemberNameUpdatedEvent().emitEvent(namePayload);
    EXPECT_STREQ(infoMap->value("name").toString().toStdString().c_str(), "Not Karl");
    EXPECT_STREQ(infoMap->value("title").toString().toStdString().c_str(), "Not Engineer");
}

TEST(EventManager, DeleteCrewMember) {

    GameState &gameState = GameState::getInstance();
    gameState.triggerSubscriptions();
    auto &spaceShip = gameState.getSpaceShip().get()->value();

    auto movedCrewMember1 = std::unique_ptr<CrewMember>(new CrewMember("James", "Pilot", {}));
    size_t crewMemberId1 = movedCrewMember1->getId();
    auto movedCrewMember2 = std::unique_ptr<CrewMember>(new CrewMember("Karl", "Engineer", {}));
    size_t crewMemberId2 = movedCrewMember2->getId();

    spaceShip.getCrewMap().insert({movedCrewMember1->getId(), std::move(movedCrewMember1)});
    spaceShip.getCrewMap().insert({movedCrewMember2->getId(), std::move(movedCrewMember2)});

    ASSERT_TRUE(util::getCrewMember(crewMemberId1));
    ASSERT_DOUBLE_EQ(crewMemberId1, util::getCrewMember(crewMemberId1).value()->getId());
    ASSERT_TRUE(util::getCrewMember(crewMemberId2));
    ASSERT_DOUBLE_EQ(crewMemberId2, util::getCrewMember(crewMemberId2).value()->getId());

    auto pointerToCrewMember1 = util::getCrewMember(crewMemberId1).value();
    CrewMemberDeletedPayload payload = { crewMemberId1, pointerToCrewMember1->getCurrentRoomId(), pointerToCrewMember1->getSkills() };
    gameState.getEventManager()->getCrewMemberDeletedEvent().emitEvent(payload);

    ASSERT_FALSE(util::getCrewMember(crewMemberId1));

    ASSERT_TRUE(util::getCrewMember(crewMemberId2));
    ASSERT_DOUBLE_EQ(crewMemberId2, util::getCrewMember(crewMemberId2).value()->getId());
}

TEST(EventManager, DeleteRoom) {

    GameState &gameState = GameState::getInstance();
    gameState.triggerSubscriptions();
    auto &spaceShip = gameState.getSpaceShip().get()->value();

    auto movedCrewMember1 = std::unique_ptr<CrewMember>(new CrewMember("James", "Pilot", {}));
    size_t crewMemberId1 = movedCrewMember1->getId();
    auto movedCrewMember2 = std::unique_ptr<CrewMember>(new CrewMember("Karl", "Engineer", {}));
    size_t crewMemberId2 = movedCrewMember2->getId();
    auto movedRoom1 = std::unique_ptr<Room>(new Room("Room 1", 1, 1, 1, RoomTypeEnum::CORRIDOR, {}));
    size_t room1Id = movedRoom1->getId();
    auto movedRoom2 = std::unique_ptr<Room>(new Room("Room 2", 1, 1, 1, RoomTypeEnum::CORRIDOR, {}));
    size_t room2Id = movedRoom2->getId();

    spaceShip.getRoomMap().insert({movedRoom1->getId(), std::move(movedRoom1)});
    spaceShip.getRoomMap().insert({movedRoom2->getId(), std::move(movedRoom2)});
    spaceShip.getCrewMap().insert({movedCrewMember1->getId(), std::move(movedCrewMember1)});
    spaceShip.getCrewMap().insert({movedCrewMember2->getId(), std::move(movedCrewMember2)});

    auto crewMember1 = util::getCrewMember(crewMemberId1).value();
    auto crewMember2 = util::getCrewMember(crewMemberId2).value();
    auto room1 = util::getRoom(room1Id).value();
    auto room2 = util::getRoom(room2Id).value();

    // move crew member 1 to room 2
    CrewMemberMovedPayload movedPayload = {crewMemberId1, std::nullopt, room2Id};
    gameState.getEventManager()->getCrewMemberMovedEvent().emitEvent(movedPayload);

    ASSERT_DOUBLE_EQ(crewMember1->getCurrentRoomId().value(), room2Id);
    ASSERT_FALSE(crewMember2->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(room1->getCrewMembersInRoom().size(), 0);
    ASSERT_DOUBLE_EQ(room2->getCrewMembersInRoom().size(), 1);

    RoomAddAdjacentRoomPayload adjacentPayload = {room1Id, room2Id};
    gameState.getEventManager()->getRoomAddAdjacentRoomEvent().emitEvent(adjacentPayload);

    // delete room 2
    gameState.getEventManager()->getRoomDeletedEvent().emitEvent(room2Id);

    ASSERT_FALSE(crewMember1->getCurrentRoomId());
    ASSERT_FALSE(crewMember2->getCurrentRoomId());
    ASSERT_DOUBLE_EQ(room1->getCrewMembersInRoom().size(), 0);
    ASSERT_DOUBLE_EQ(room1->getAdjacentRooms().size(), 0);
    ASSERT_FALSE(util::getRoom(room2Id));
}
