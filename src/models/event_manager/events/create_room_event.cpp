#include "create_room_event.hpp"
#include "get_room.hpp"
#include "get_room_list.hpp"
#include "room.hpp"
#include "room_type.hpp"
#include <cstddef>
#include <memory>
#include <optional>
#include <qhashfunctions.h>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

void CreateRoomEvent::emitEvent(size_t &roomId) {
    for (auto subscriber : this->subscribers) {
        subscriber->handleRoomCreated(roomId);
    }
}

std::optional<size_t> CreateRoomEvent::createRoom(
    std::string &&name,
    size_t crewCapacity,
    size_t storageCapacity,
    size_t size,
    RoomTypeEnum type,
    const std::vector<size_t> &adjacentRoomsIds
) {
    auto room = std::unique_ptr<Room>(new Room(
        std::move(name),
        crewCapacity,
        storageCapacity,
        size,
        type,
        {}
    ));

    size_t roomId = room->getId();

    for (size_t adjacentRoomId : adjacentRoomsIds) {
        // TODO: race condition
        auto optionalRoom = util::getRoom(adjacentRoomId);
        if (!optionalRoom) continue;
        optionalRoom.value()->addAdjacentRoom(roomId);
        room->addAdjacentRoom(adjacentRoomId);
    }

    // TODO: Race condition
    auto optionalRoomList = util::getRoomList();
    if (!optionalRoomList) return std::nullopt;
    optionalRoomList.value()->insert({roomId, std::move(room)});

    this->emitEvent(roomId);

    return roomId;
}

std::optional<size_t> CreateRoomEvent::createRoom(
    QString name,
    QString crewCapacity,
    QString storageCapacity,
    QString size,
    RoomTypeEnum type,
    QList<size_t> *adjacentRoomsIds
) { 
    size_t crewCapacityNumber = -1;
    size_t storageCapacityNumber = -1;
    size_t sizeNumber = -1;
    auto stream = std::stringstream(crewCapacity.toStdString());
    stream >> crewCapacityNumber;
    stream.clear(); stream.str(storageCapacity.toStdString());
    stream >> storageCapacityNumber;
    stream.clear(); stream.str(size.toStdString());
    stream >> sizeNumber;

    std::vector<size_t> roomIdsAsVector;
    roomIdsAsVector.reserve(adjacentRoomsIds->size());
    std::vector<Room *> roomPointers;
    roomPointers.reserve(adjacentRoomsIds->size());

    for (size_t roomId : *adjacentRoomsIds) {
        auto optionalRoom = util::getRoom(roomId);
        if (!optionalRoom) continue;
        roomIdsAsVector.push_back(roomId);
    }

    return this->createRoom(
        name.toStdString(),
        crewCapacityNumber,
        storageCapacityNumber,
        sizeNumber,
        type,
        roomIdsAsVector
    );
}
