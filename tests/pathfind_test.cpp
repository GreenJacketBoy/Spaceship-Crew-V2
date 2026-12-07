#include <cstddef>
#include <gtest/gtest.h>
#include <optional>
#include "game_state.hpp"
#include "room_add_adjacent_room_event.hpp"
#include "room_type.hpp"
#include "pathfind_next_room.hpp"

TEST(PathfindNextRoom, AdjacentToStart) {
  size_t crewCapacity = 15, storageCapacity = 5, size = 30;

  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  std::array<size_t, 3> roomIds = {
    createRoom.createRoom("test room 1", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
    createRoom.createRoom("test room 2", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
  };

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();

  RoomAddAdjacentRoomPayload payload_1 = {roomIds.at(0), roomIds.at(1)};
  addAdjacent.emitEvent(payload_1);

  auto nextRoom = util::pathfind::nextRoom(roomIds.at(0), roomIds.at(1), {}, {}, {});

  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_DOUBLE_EQ(nextRoom.nextRoomId.value().value(), roomIds.at(1));
}

TEST(PathfindNextRoom, StraightLine) {
  size_t crewCapacity = 15, storageCapacity = 5, size = 30;

  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  std::array<size_t, 3> roomIds = {
    createRoom.createRoom("test room 1", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
    createRoom.createRoom("test room 2", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
    createRoom.createRoom("test room 3", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
  };

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();

  RoomAddAdjacentRoomPayload payload_1 = {roomIds.at(0), roomIds.at(1)};
  addAdjacent.emitEvent(payload_1);

  RoomAddAdjacentRoomPayload payload_2 = {roomIds.at(1), roomIds.at(2)};
  addAdjacent.emitEvent(payload_2);

  auto nextRoom = util::pathfind::nextRoom(roomIds.at(0), roomIds.at(2), {}, {}, {});

  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_DOUBLE_EQ(nextRoom.nextRoomId.value().value(), roomIds.at(1));
}

TEST(PathfindNextRoom, AlreadyArrived) {
  size_t crewCapacity = 15, storageCapacity = 5, size = 30;

  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  std::array<size_t, 3> roomIds = {
    createRoom.createRoom("test room 1", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
    createRoom.createRoom("test room 2", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
    createRoom.createRoom("test room 3", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
  };

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();

  // Room 1 <-> Room 2
  RoomAddAdjacentRoomPayload payload_1 = {roomIds.at(0), roomIds.at(1)};
  addAdjacent.emitEvent(payload_1);

  // Room 2 <-> Room 3
  RoomAddAdjacentRoomPayload payload_2 = {roomIds.at(1), roomIds.at(2)};
  addAdjacent.emitEvent(payload_2);

  auto nextRoom = util::pathfind::nextRoom(roomIds.at(0), roomIds.at(0), {}, {}, {});
  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_DOUBLE_EQ(nextRoom.nextRoomId.value().value(), roomIds.at(0));
}

TEST(PathfindNextRoom, StraightLineOf4Rooms) {
  size_t crewCapacity = 15, storageCapacity = 5, size = 30;

  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  std::array<size_t, 4> roomIds = {
    createRoom.createRoom("test room 1", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
    createRoom.createRoom("test room 2", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
    createRoom.createRoom("test room 3", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
    createRoom.createRoom("test room 4", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
  };

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();

  // Room 1 <-> Room 2
  RoomAddAdjacentRoomPayload payload_1 = {roomIds.at(0), roomIds.at(1)};
  addAdjacent.emitEvent(payload_1);

  // Room 2 <-> Room 3
  RoomAddAdjacentRoomPayload payload_2 = {roomIds.at(1), roomIds.at(2)};
  addAdjacent.emitEvent(payload_2);

  // Room 3 <-> Room 4
  RoomAddAdjacentRoomPayload payload_3 = {roomIds.at(2), roomIds.at(3)};
  addAdjacent.emitEvent(payload_3);

  auto nextRoom = util::pathfind::nextRoom(roomIds.at(0), roomIds.at(3), {}, {}, {});
  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_DOUBLE_EQ(nextRoom.nextRoomId.value().value(), roomIds.at(1));
}

TEST(PathfindNextRoom, CannotReach_1) {
  size_t crewCapacity = 15, storageCapacity = 5, size = 30;

  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  std::array<size_t, 3> roomIds = {
    createRoom.createRoom("test room 1", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
    createRoom.createRoom("test room 2", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
    createRoom.createRoom("test room 3", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
  };

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();

  // Room 1 <-> Room 2
  RoomAddAdjacentRoomPayload payload_1 = {roomIds.at(0), roomIds.at(1)};
  addAdjacent.emitEvent(payload_1);

  auto nextRoom = util::pathfind::nextRoom(roomIds.at(0), roomIds.at(2), {}, {}, {});
  ASSERT_FALSE(nextRoom.nextRoomId);
}

TEST(PathfindNextRoom, CannotReach_2) {
  size_t crewCapacity = 15, storageCapacity = 5, size = 30;

  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  std::array<size_t, 3> roomIds = {
    createRoom.createRoom("test room 1", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
    createRoom.createRoom("test room 2", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value(),
  };

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();

  auto nextRoom = util::pathfind::nextRoom(roomIds.at(0), roomIds.at(1), {}, {}, {});
  ASSERT_FALSE(nextRoom.nextRoomId);
}

TEST(PathfindNextRoom, CannotReach_3) {
  size_t crewCapacity = 15, storageCapacity = 5, size = 30;

  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  size_t existingRoomId = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value();
  size_t deletedRoomId = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, size, RoomTypeEnum::MEDBAY, {}).value();

  RoomAddAdjacentRoomPayload payload = {existingRoomId, deletedRoomId};
  GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent().emitEvent(payload);

  GameState::getInstance().getEventManager()->getRoomDeletedEvent().emitEvent(deletedRoomId);

  auto nextRoom = util::pathfind::nextRoom(existingRoomId, deletedRoomId, {}, {}, {});
  ASSERT_FALSE(nextRoom.nextRoomId);
}


TEST(PathfindNextRoom, ShortestBetween2Paths_1) {
  size_t crewCapacity = 15, storageCapacity = 5;

  //          -> Room_2 (1)  <-
  // Room_1 <                   > Room_4
  //          -> Room_3 (3)  <- 
  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  size_t room_1 = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_2 = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_3 = createRoom.createRoom("test room 3", crewCapacity, storageCapacity, 3, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_4 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();
 
  RoomAddAdjacentRoomPayload payload_1 = {room_1, room_2};
  addAdjacent.emitEvent(payload_1); // Room_1 <-> Room_2
  
  RoomAddAdjacentRoomPayload payload_2 = {room_1, room_3};
  addAdjacent.emitEvent(payload_2); // Room 1 <-> Room 3

  RoomAddAdjacentRoomPayload payload_3 = {room_4, room_2};
  addAdjacent.emitEvent(payload_3); // Room 4 <-> Room 2

  RoomAddAdjacentRoomPayload payload_4 = {room_4, room_3};
  addAdjacent.emitEvent(payload_4); // Room 4 <-> Room 3

  auto nextRoom = util::pathfind::nextRoom(room_1, room_4, {}, {}, {});
  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_DOUBLE_EQ(nextRoom.nextRoomId.value().value(), room_2);
}

TEST(PathfindNextRoom, ShortestBetween2Paths_2) {
  size_t crewCapacity = 15, storageCapacity = 5;

  //          -> Room_2 (1) <-> Room_4 (1)  <-
  // Room_1 <                                  > Room_6
  //          -> Room_3 (3) <-> Room_5 (3)  <- 
  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  size_t room_1 = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_2 = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_3 = createRoom.createRoom("test room 3", crewCapacity, storageCapacity, 3, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_4 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_5 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 3, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_6 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();
 
  RoomAddAdjacentRoomPayload payload_1 = {room_1, room_2};
  addAdjacent.emitEvent(payload_1); // Room_1 <-> Room_2
  
  RoomAddAdjacentRoomPayload payload_2 = {room_1, room_3};
  addAdjacent.emitEvent(payload_2); // Room 1 <-> Room 3

  RoomAddAdjacentRoomPayload payload_3 = {room_2, room_4};
  addAdjacent.emitEvent(payload_3); // Room 2 <-> Room 4

  RoomAddAdjacentRoomPayload payload_4 = {room_3, room_5};
  addAdjacent.emitEvent(payload_4); // Room 3 <-> Room 5

  RoomAddAdjacentRoomPayload payload_5 = {room_6, room_4};
  addAdjacent.emitEvent(payload_5); // Room 6 <-> Room 4

  RoomAddAdjacentRoomPayload payload_6 = {room_6, room_5};
  addAdjacent.emitEvent(payload_6); // Room 6 <-> Room 5

  auto nextRoom = util::pathfind::nextRoom(room_1, room_6, {}, {}, {});
  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_DOUBLE_EQ(nextRoom.nextRoomId.value().value(), room_2);
}

TEST(PathfindNextRoom, ShortestBetween2Paths_3) {
  size_t crewCapacity = 15, storageCapacity = 5;

  //          -> Room_2 (3) <-> Room_4 (1)  <-
  // Room_1 <                                  > Room_6
  //          -> Room_3 (3) <-> Room_5 (3)  <- 
  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  size_t room_1 = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_2 = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, 3, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_3 = createRoom.createRoom("test room 3", crewCapacity, storageCapacity, 3, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_4 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_5 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 3, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_6 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();
 
  RoomAddAdjacentRoomPayload payload_1 = {room_1, room_2};
  addAdjacent.emitEvent(payload_1); // Room_1 <-> Room_2
  
  RoomAddAdjacentRoomPayload payload_2 = {room_1, room_3};
  addAdjacent.emitEvent(payload_2); // Room 1 <-> Room 3

  RoomAddAdjacentRoomPayload payload_3 = {room_2, room_4};
  addAdjacent.emitEvent(payload_3); // Room 2 <-> Room 4

  RoomAddAdjacentRoomPayload payload_4 = {room_3, room_5};
  addAdjacent.emitEvent(payload_4); // Room 3 <-> Room 5

  RoomAddAdjacentRoomPayload payload_5 = {room_6, room_4};
  addAdjacent.emitEvent(payload_5); // Room 6 <-> Room 4

  RoomAddAdjacentRoomPayload payload_6 = {room_6, room_5};
  addAdjacent.emitEvent(payload_6); // Room 6 <-> Room 5

  auto nextRoom = util::pathfind::nextRoom(room_1, room_6, {}, {}, {});
  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_DOUBLE_EQ(nextRoom.nextRoomId.value().value(), room_2);
}

TEST(PathfindNextRoom, ShortestBetween2Paths_4) {
  size_t crewCapacity = 15, storageCapacity = 5;

  //          -> Room_2 (1) <-> Room_4 (9)  <-
  // Room_1 <                                  > Room_6
  //          -> Room_3 (3) <-> Room_5 (3)  <- 
  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  size_t room_1 = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_2 = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_3 = createRoom.createRoom("test room 3", crewCapacity, storageCapacity, 3, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_4 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 9, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_5 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 3, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_6 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();
 
  RoomAddAdjacentRoomPayload payload_1 = {room_1, room_2};
  addAdjacent.emitEvent(payload_1); // Room_1 <-> Room_2
  
  RoomAddAdjacentRoomPayload payload_2 = {room_1, room_3};
  addAdjacent.emitEvent(payload_2); // Room 1 <-> Room 3

  RoomAddAdjacentRoomPayload payload_3 = {room_2, room_4};
  addAdjacent.emitEvent(payload_3); // Room 2 <-> Room 4

  RoomAddAdjacentRoomPayload payload_4 = {room_3, room_5};
  addAdjacent.emitEvent(payload_4); // Room 3 <-> Room 5

  RoomAddAdjacentRoomPayload payload_5 = {room_6, room_4};
  addAdjacent.emitEvent(payload_5); // Room 6 <-> Room 4

  RoomAddAdjacentRoomPayload payload_6 = {room_6, room_5};
  addAdjacent.emitEvent(payload_6); // Room 6 <-> Room 5

  auto nextRoom = util::pathfind::nextRoom(room_1, room_6, {}, {}, {});
  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_DOUBLE_EQ(nextRoom.nextRoomId.value().value(), room_3);
}

TEST(PathfindNextRoom, ShortestBetween3Paths_1) {
  size_t crewCapacity = 15, storageCapacity = 5;

  //          |-> Room_2 (3) <-|
  // Room_1 <-|-> Room_3 (1) <-|-> Room_5
  //          |-> Room_4 (5) <-|
  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  size_t room_1 = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_2 = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, 3, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_3 = createRoom.createRoom("test room 3", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_4 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 5, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_5 = createRoom.createRoom("test room 5", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();
 
  RoomAddAdjacentRoomPayload payload_1 = {room_1, room_2};
  addAdjacent.emitEvent(payload_1); // Room_1 <-> Room_2
  
  RoomAddAdjacentRoomPayload payload_2 = {room_1, room_3};
  addAdjacent.emitEvent(payload_2); // Room 1 <-> Room 3

  RoomAddAdjacentRoomPayload payload_3 = {room_1, room_4};
  addAdjacent.emitEvent(payload_3); // Room 1 <-> Room 4

  RoomAddAdjacentRoomPayload payload_4 = {room_5, room_2};
  addAdjacent.emitEvent(payload_4); // Room 5 <-> Room 2

  RoomAddAdjacentRoomPayload payload_5 = {room_5, room_3};
  addAdjacent.emitEvent(payload_5); // Room 5 <-> Room 3

  RoomAddAdjacentRoomPayload payload_6 = {room_5, room_4};
  addAdjacent.emitEvent(payload_6); // Room 5 <-> Room 4

  auto nextRoom = util::pathfind::nextRoom(room_1, room_5, {}, {}, {});
  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_DOUBLE_EQ(nextRoom.nextRoomId.value().value(), room_3);
}

TEST(PathfindNextRoom, ShortestBetween3Paths_2) {
  size_t crewCapacity = 15, storageCapacity = 5;

  //          |-> Room_2 (3) <-> Room_3 (3) <-|
  // Room_1 <-|-> Room_4 (1) <-> Room_5 (1) <-|-> Room_8
  //          |-> Room_6 (5) <-> Room_7 (5) <-|
  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  size_t room_1 = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_2 = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, 3, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_3 = createRoom.createRoom("test room 3", crewCapacity, storageCapacity, 3, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_4 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_5 = createRoom.createRoom("test room 5", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_6 = createRoom.createRoom("test room 6", crewCapacity, storageCapacity, 5, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_7 = createRoom.createRoom("test room 7", crewCapacity, storageCapacity, 5, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_8 = createRoom.createRoom("test room 8", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();
 
  RoomAddAdjacentRoomPayload payload_1 = {room_1, room_2};
  addAdjacent.emitEvent(payload_1); // Room_1 <-> Room_2
  
  RoomAddAdjacentRoomPayload payload_2 = {room_1, room_4};
  addAdjacent.emitEvent(payload_2); // Room 1 <-> Room 3

  RoomAddAdjacentRoomPayload payload_3 = {room_1, room_6};
  addAdjacent.emitEvent(payload_3); // Room 1 <-> Room 4

  RoomAddAdjacentRoomPayload payload_4 = {room_2, room_3};
  addAdjacent.emitEvent(payload_4); // Room 2 <-> Room 3

  RoomAddAdjacentRoomPayload payload_5 = {room_4, room_5};
  addAdjacent.emitEvent(payload_5); // Room 4 <-> Room 5

  RoomAddAdjacentRoomPayload payload_6 = {room_6, room_7};
  addAdjacent.emitEvent(payload_6); // Room 6 <-> Room 7

  RoomAddAdjacentRoomPayload payload_7 = {room_8, room_3};
  addAdjacent.emitEvent(payload_7); // Room 8 <-> Room 3

  RoomAddAdjacentRoomPayload payload_8 = {room_8, room_5};
  addAdjacent.emitEvent(payload_8); // Room 8 <-> Room 5

  RoomAddAdjacentRoomPayload payload_9 = {room_8, room_7};
  addAdjacent.emitEvent(payload_9); // Room 8 <-> Room 7

  auto nextRoom = util::pathfind::nextRoom(room_1, room_8, {}, {}, {});
  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_DOUBLE_EQ(nextRoom.nextRoomId.value().value(), room_4);
}

TEST(PathfindNextRoom, ShortestBetween3Paths_3) {
  size_t crewCapacity = 15, storageCapacity = 5;

  //          |-> Room_2 (1) <-> Room_3 (4) <-|
  // Room_1 <-|-> Room_4 (3) <-> Room_5 (1) <-|-> Room_8
  //          |-> Room_6 (5) <-> Room_7 (1) <-|
  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  size_t room_1 = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_2 = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_3 = createRoom.createRoom("test room 3", crewCapacity, storageCapacity, 4, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_4 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 3, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_5 = createRoom.createRoom("test room 5", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_6 = createRoom.createRoom("test room 6", crewCapacity, storageCapacity, 5, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_7 = createRoom.createRoom("test room 7", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_8 = createRoom.createRoom("test room 8", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();
 
  RoomAddAdjacentRoomPayload payload_1 = {room_1, room_2};
  addAdjacent.emitEvent(payload_1); // Room_1 <-> Room_2
  
  RoomAddAdjacentRoomPayload payload_2 = {room_1, room_4};
  addAdjacent.emitEvent(payload_2); // Room 1 <-> Room 3

  RoomAddAdjacentRoomPayload payload_3 = {room_1, room_6};
  addAdjacent.emitEvent(payload_3); // Room 1 <-> Room 4

  RoomAddAdjacentRoomPayload payload_4 = {room_2, room_3};
  addAdjacent.emitEvent(payload_4); // Room 2 <-> Room 3

  RoomAddAdjacentRoomPayload payload_5 = {room_4, room_5};
  addAdjacent.emitEvent(payload_5); // Room 4 <-> Room 5

  RoomAddAdjacentRoomPayload payload_6 = {room_6, room_7};
  addAdjacent.emitEvent(payload_6); // Room 6 <-> Room 7

  RoomAddAdjacentRoomPayload payload_7 = {room_8, room_3};
  addAdjacent.emitEvent(payload_7); // Room 8 <-> Room 3

  RoomAddAdjacentRoomPayload payload_8 = {room_8, room_5};
  addAdjacent.emitEvent(payload_8); // Room 8 <-> Room 5

  RoomAddAdjacentRoomPayload payload_9 = {room_8, room_7};
  addAdjacent.emitEvent(payload_9); // Room 8 <-> Room 7

  auto nextRoom = util::pathfind::nextRoom(room_1, room_8, {}, {}, {});
  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_DOUBLE_EQ(nextRoom.nextRoomId.value().value(), room_4);
}

TEST(PathfindNextRoom, ShortestBetween3PathsWith2PathOfSameLength_1) {
  size_t crewCapacity = 15, storageCapacity = 5;

  //          |-> Room_2 (1) <-> Room_3 (4) <-|
  // Room_1 <-|-> Room_4 (1) <-> Room_5 (4) <-|-> Room_8
  //          |-> Room_6 (5) <-> Room_7 (5) <-|
  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  size_t room_1 = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_2 = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_3 = createRoom.createRoom("test room 3", crewCapacity, storageCapacity, 4, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_4 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_5 = createRoom.createRoom("test room 5", crewCapacity, storageCapacity, 4, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_6 = createRoom.createRoom("test room 6", crewCapacity, storageCapacity, 5, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_7 = createRoom.createRoom("test room 7", crewCapacity, storageCapacity, 5, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_8 = createRoom.createRoom("test room 8", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();
 
  RoomAddAdjacentRoomPayload payload_1 = {room_1, room_2};
  addAdjacent.emitEvent(payload_1); // Room_1 <-> Room_2
  
  RoomAddAdjacentRoomPayload payload_2 = {room_1, room_4};
  addAdjacent.emitEvent(payload_2); // Room 1 <-> Room 3

  RoomAddAdjacentRoomPayload payload_3 = {room_1, room_6};
  addAdjacent.emitEvent(payload_3); // Room 1 <-> Room 4

  RoomAddAdjacentRoomPayload payload_4 = {room_2, room_3};
  addAdjacent.emitEvent(payload_4); // Room 2 <-> Room 3

  RoomAddAdjacentRoomPayload payload_5 = {room_4, room_5};
  addAdjacent.emitEvent(payload_5); // Room 4 <-> Room 5

  RoomAddAdjacentRoomPayload payload_6 = {room_6, room_7};
  addAdjacent.emitEvent(payload_6); // Room 6 <-> Room 7

  RoomAddAdjacentRoomPayload payload_7 = {room_8, room_3};
  addAdjacent.emitEvent(payload_7); // Room 8 <-> Room 3

  RoomAddAdjacentRoomPayload payload_8 = {room_8, room_5};
  addAdjacent.emitEvent(payload_8); // Room 8 <-> Room 5

  RoomAddAdjacentRoomPayload payload_9 = {room_8, room_7};
  addAdjacent.emitEvent(payload_9); // Room 8 <-> Room 7

  auto nextRoom = util::pathfind::nextRoom(room_1, room_8, {}, {}, {});
  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_TRUE(nextRoom.nextRoomId.value() == room_2 || nextRoom.nextRoomId.value() == room_4);
}

TEST(PathfindNextRoom, ShortestBetween3PathsWith2PathOfSameLength_2) {
  size_t crewCapacity = 15, storageCapacity = 5;

  //          |-> Room_2 (1) <-> Room_3 (4) <-|
  // Room_1 <-|-> Room_4 (1) <-> Room_5 (4) <-|-> Room_8
  //          |-> Room_6 (1) <-> Room_7 (1) <-|
  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  size_t room_1 = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_2 = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_3 = createRoom.createRoom("test room 3", crewCapacity, storageCapacity, 4, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_4 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_5 = createRoom.createRoom("test room 5", crewCapacity, storageCapacity, 4, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_6 = createRoom.createRoom("test room 6", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_7 = createRoom.createRoom("test room 7", crewCapacity, storageCapacity, 1, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_8 = createRoom.createRoom("test room 8", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();
 
  RoomAddAdjacentRoomPayload payload_1 = {room_1, room_2};
  addAdjacent.emitEvent(payload_1); // Room_1 <-> Room_2
  
  RoomAddAdjacentRoomPayload payload_2 = {room_1, room_4};
  addAdjacent.emitEvent(payload_2); // Room 1 <-> Room 3

  RoomAddAdjacentRoomPayload payload_3 = {room_1, room_6};
  addAdjacent.emitEvent(payload_3); // Room 1 <-> Room 4

  RoomAddAdjacentRoomPayload payload_4 = {room_2, room_3};
  addAdjacent.emitEvent(payload_4); // Room 2 <-> Room 3

  RoomAddAdjacentRoomPayload payload_5 = {room_4, room_5};
  addAdjacent.emitEvent(payload_5); // Room 4 <-> Room 5

  RoomAddAdjacentRoomPayload payload_6 = {room_6, room_7};
  addAdjacent.emitEvent(payload_6); // Room 6 <-> Room 7

  RoomAddAdjacentRoomPayload payload_7 = {room_8, room_3};
  addAdjacent.emitEvent(payload_7); // Room 8 <-> Room 3

  RoomAddAdjacentRoomPayload payload_8 = {room_8, room_5};
  addAdjacent.emitEvent(payload_8); // Room 8 <-> Room 5

  RoomAddAdjacentRoomPayload payload_9 = {room_8, room_7};
  addAdjacent.emitEvent(payload_9); // Room 8 <-> Room 7

  auto nextRoom = util::pathfind::nextRoom(room_1, room_8, {}, {}, {});
  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_DOUBLE_EQ(nextRoom.nextRoomId.value().value(), room_6);
}

TEST(PathfindNextRoom, ShortestBetween2PathsOfSameLength_1) {
  size_t crewCapacity = 15, storageCapacity = 5;

  //          -> Room_2 (3)  <-
  // Room_1 <                   > Room_4
  //          -> Room_3 (3)  <- 
  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  size_t room_1 = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_2 = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, 3, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_3 = createRoom.createRoom("test room 3", crewCapacity, storageCapacity, 3, RoomTypeEnum::MEDBAY, {}).value();
  size_t room_4 = createRoom.createRoom("test room 4", crewCapacity, storageCapacity, 0, RoomTypeEnum::MEDBAY, {}).value();

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();
 
  RoomAddAdjacentRoomPayload payload_1 = {room_1, room_2};
  addAdjacent.emitEvent(payload_1); // Room_1 <-> Room_2
  
  RoomAddAdjacentRoomPayload payload_2 = {room_1, room_3};
  addAdjacent.emitEvent(payload_2); // Room 1 <-> Room 3

  RoomAddAdjacentRoomPayload payload_3 = {room_4, room_2};
  addAdjacent.emitEvent(payload_3); // Room 4 <-> Room 2

  RoomAddAdjacentRoomPayload payload_4 = {room_4, room_3};
  addAdjacent.emitEvent(payload_4); // Room 4 <-> Room 3

  auto nextRoom = util::pathfind::nextRoom(room_1, room_4, {}, {}, {});
  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_TRUE(nextRoom.nextRoomId.value() == room_2 || nextRoom.nextRoomId.value() == room_3);
}

TEST(PathfindNextRoom, StraightLineToAirlockGoingOutside) {
  size_t crewCapacity = 15, storageCapacity = 5, size = 30;

  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  size_t room_1 = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, size, RoomTypeEnum::CORRIDOR, {}).value();
  size_t room_2 = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, size, RoomTypeEnum::CORRIDOR, {}).value();
  size_t room_3 = createRoom.createRoom("test room 3", crewCapacity, storageCapacity, size, RoomTypeEnum::AIRLOCK, {}).value();

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();

  RoomAddAdjacentRoomPayload payload_1 = {room_1, room_2};
  addAdjacent.emitEvent(payload_1);

  RoomAddAdjacentRoomPayload payload_2 = {room_2, room_3};
  addAdjacent.emitEvent(payload_2);

  auto nextRoom = util::pathfind::nextRoom(room_1, std::nullopt, {}, {}, {});

  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_DOUBLE_EQ(nextRoom.nextRoomId.value().value(), room_2);
}

TEST(PathfindNextRoom, AlreadyAtAirlockGoingOutside) {
  size_t crewCapacity = 15, storageCapacity = 5, size = 30;

  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  size_t room_1 = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, size, RoomTypeEnum::CORRIDOR, {}).value();
  size_t room_2 = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, size, RoomTypeEnum::CORRIDOR, {}).value();
  size_t room_3 = createRoom.createRoom("test room 3", crewCapacity, storageCapacity, size, RoomTypeEnum::AIRLOCK, {}).value();

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();

  RoomAddAdjacentRoomPayload payload_1 = {room_1, room_2};
  addAdjacent.emitEvent(payload_1);

  RoomAddAdjacentRoomPayload payload_2 = {room_2, room_3};
  addAdjacent.emitEvent(payload_2);

  auto nextRoom = util::pathfind::nextRoom(room_3, std::nullopt, {}, {}, {});

  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_FALSE(nextRoom.nextRoomId.value());
}

TEST(PathfindNextRoom, OutsideGoingInside) {
  size_t crewCapacity = 15, storageCapacity = 5, size = 30;

  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  size_t room_1 = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, size, RoomTypeEnum::CORRIDOR, {}).value();
  size_t room_2 = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, size, RoomTypeEnum::CORRIDOR, {}).value();
  size_t room_3 = createRoom.createRoom("test room 3", crewCapacity, storageCapacity, size, RoomTypeEnum::AIRLOCK, {}).value();

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();

  RoomAddAdjacentRoomPayload payload_1 = {room_1, room_2};
  addAdjacent.emitEvent(payload_1);

  RoomAddAdjacentRoomPayload payload_2 = {room_2, room_3};
  addAdjacent.emitEvent(payload_2);

  auto nextRoom = util::pathfind::nextRoom(std::nullopt, room_1, {}, {}, {});

  ASSERT_TRUE(nextRoom.nextRoomId);
  ASSERT_DOUBLE_EQ(nextRoom.nextRoomId.value().value(), room_3);
}

TEST(PathfindNextRoom, OutsideNoWayInside) {
  size_t crewCapacity = 15, storageCapacity = 5, size = 30;

  auto &createRoom = GameState::getInstance().getEventManager()->getCreateRoomEvent();
  size_t room_1 = createRoom.createRoom("test room 1", crewCapacity, storageCapacity, size, RoomTypeEnum::CORRIDOR, {}).value();
  size_t room_2 = createRoom.createRoom("test room 2", crewCapacity, storageCapacity, size, RoomTypeEnum::CORRIDOR, {}).value();
  size_t room_3 = createRoom.createRoom("test room 3", crewCapacity, storageCapacity, size, RoomTypeEnum::CORRIDOR, {}).value();

  auto &addAdjacent = GameState::getInstance().getEventManager()->getRoomAddAdjacentRoomEvent();

  RoomAddAdjacentRoomPayload payload_1 = {room_1, room_2};
  addAdjacent.emitEvent(payload_1);

  RoomAddAdjacentRoomPayload payload_2 = {room_2, room_3};
  addAdjacent.emitEvent(payload_2);

  auto nextRoom = util::pathfind::nextRoom(std::nullopt, room_1, {}, {}, {});

  ASSERT_FALSE(nextRoom.nextRoomId);
}
