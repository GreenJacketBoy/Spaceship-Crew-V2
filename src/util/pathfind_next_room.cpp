#include "pathfind_next_room.hpp"
#include "get_room.hpp"
#include <cstddef>
#include <optional>
#include <qdebug.h>
#include <qlogging.h>
#include <stdexcept>
#include <utility>
#include "room.hpp"
#include "room_type.hpp"

util::pathfind::NextRoomReturnValue util::pathfind::nextRoom(size_t startRoomId, size_t destinationRoomId, std::unordered_map<size_t, size_t> &&roomNodes, std::unordered_set<size_t> &&visited, std::unordered_map<size_t, size_t> &&unvisited) {
    struct NextRoom {
        size_t id;
        size_t weight;
    };
    size_t currentRoomId = startRoomId;
    bool destinationReached = false;
    std::optional<size_t> roomRightBefore;
    std::optional<NextRoom> nextRoom;
    size_t currentMaxWeight = std::numeric_limits<size_t>::max();

    if (startRoomId == destinationRoomId) {
        return {
            std::move(roomNodes),
            std::move(visited),
            std::move(unvisited),
            destinationRoomId,
        };
    }

    do {
        for (auto &[roomId, associatedRoom] : unvisited) {
            size_t weight = roomNodes.at(roomId);
            if (!visited.contains(roomId) && weight < currentMaxWeight) {
                currentRoomId = roomId;
                currentMaxWeight = weight;
            }
        }
        currentMaxWeight = std::numeric_limits<size_t>::max();
        auto optionalCurrentRoom = getRoom(currentRoomId);
        if (!optionalCurrentRoom) return {
            // yeah that's an easy bailout for a situation that's a bit catastrophic, basically hoping the next tick calculates it correctly
            std::move(roomNodes),
            std::move(visited),
            std::move(unvisited),
            std::nullopt,
        };
        size_t currentRoomSize = optionalCurrentRoom.value()->getSize();
        if (currentRoomId == startRoomId) { // TODO: race condition
            for (size_t adjacentRoomId : optionalCurrentRoom.value()->getAdjacentRooms()) {
                if (adjacentRoomId == destinationRoomId) {
                    return {
                        std::move(roomNodes),
                        std::move(visited),
                        std::move(unvisited),
                        destinationRoomId,
                    };
                }
            }
        }

        try {
            currentRoomSize += roomNodes.at(roomRightBefore.value());
        } catch (std::out_of_range) {} catch (std::bad_optional_access) {}

        if (currentRoomId == destinationRoomId) {
            // return {
            //     std::move(roomNodes),
            //     std::move(visited),
            //     std::move(unvisited),
            //     unvisited.at(currentRoomId),
            // };
            try {
                if (!nextRoom || nextRoom.value().weight > currentRoomSize)
                    nextRoom = {unvisited.at(currentRoomId), currentRoomSize};
                // optionalCurrentRoomUnvisitedValue = ;
            } catch (std::out_of_range) {}
        }

        roomNodes.insert_or_assign(currentRoomId, roomRightBefore ? currentRoomSize : 0);
        if (currentRoomId != destinationRoomId) visited.insert(currentRoomId);
        std::optional<size_t> optionalCurrentRoomUnvisitedValue;
        try {
            optionalCurrentRoomUnvisitedValue = unvisited.at(currentRoomId);
        } catch (std::out_of_range) {}
        unvisited.erase(currentRoomId);
        roomRightBefore = currentRoomId;

        // TODO: race condition
        for (size_t adjacentRoomId : optionalCurrentRoom.value()->getAdjacentRooms()) {
            if (visited.contains(adjacentRoomId)) continue;
            auto optionalAdjacentRoom = getRoom(adjacentRoomId);
            if (!optionalAdjacentRoom) return {
                std::move(roomNodes),
                std::move(visited),
                std::move(unvisited),
                std::nullopt,
            };
            roomNodes.insert_or_assign(adjacentRoomId, currentRoomSize + optionalAdjacentRoom.value()->getSize());
            unvisited.insert_or_assign(adjacentRoomId, optionalCurrentRoomUnvisitedValue ? optionalCurrentRoomUnvisitedValue.value() : adjacentRoomId);
        }


    } while (!unvisited.empty());

    return {
        std::move(roomNodes),
        std::move(visited),
        std::move(unvisited),
        nextRoom ? std::make_optional(nextRoom.value().id) : std::nullopt,
    };
}

util::pathfind::NextRoomReturnValue util::pathfind::nextRoom(size_t startRoomId, RoomTypeEnum destinationRoomType, std::unordered_map<size_t, size_t> &&roomNodes, std::unordered_set<size_t> &&visited, std::unordered_map<size_t, size_t> &&unvisited) {
    struct NextRoom {
        size_t id;
        size_t weight;
    };
    size_t currentRoomId = startRoomId;
    bool destinationReached = false;
    std::optional<size_t> roomRightBefore;
    std::optional<NextRoom> nextRoom;
    size_t currentMaxWeight = std::numeric_limits<size_t>::max();

    auto optionalStartRoom = getRoom(startRoomId);
    if (optionalStartRoom && optionalStartRoom.value()->getType() == destinationRoomType) {
        return {
            std::move(roomNodes),
            std::move(visited),
            std::move(unvisited),
            startRoomId,
        };
    }

    do {
        for (auto &[roomId, associatedRoom] : unvisited) {
            size_t weight = roomNodes.at(roomId);
            if (!visited.contains(roomId) && weight < currentMaxWeight) {
                currentRoomId = roomId;
                currentMaxWeight = weight;
            }
        }
        currentMaxWeight = std::numeric_limits<size_t>::max();
        auto optionalCurrentRoom = getRoom(currentRoomId);
        if (!optionalCurrentRoom) return {
            // yeah that's an easy bailout for a situation that's a bit catastrophic, basically hoping the next tick calculates it correctly
            std::move(roomNodes),
            std::move(visited),
            std::move(unvisited),
            std::nullopt,
        };
        size_t currentRoomSize = optionalCurrentRoom.value()->getSize();
        if (currentRoomId == startRoomId) { // TODO: race condition
            for (size_t adjacentRoomId : optionalCurrentRoom.value()->getAdjacentRooms()) {
                auto optionalAdjacentRoom = util::getRoom(adjacentRoomId);
                if (optionalAdjacentRoom && optionalAdjacentRoom.value()->getType() == destinationRoomType) {
                    return {
                        std::move(roomNodes),
                        std::move(visited),
                        std::move(unvisited),
                        adjacentRoomId,
                    };
                }
            }
        }

        try {
            currentRoomSize += roomNodes.at(roomRightBefore.value());
        } catch (std::out_of_range) {} catch (std::bad_optional_access) {}

        if (optionalCurrentRoom.value()->getType() == destinationRoomType) {
            // return {
            //     std::move(roomNodes),
            //     std::move(visited),
            //     std::move(unvisited),
            //     unvisited.at(currentRoomId),
            // };
            try {
                if (!nextRoom || nextRoom.value().weight > currentRoomSize)
                    nextRoom = {unvisited.at(currentRoomId), currentRoomSize};
                // optionalCurrentRoomUnvisitedValue = ;
            } catch (std::out_of_range) {}
        }

        roomNodes.insert_or_assign(currentRoomId, roomRightBefore ? currentRoomSize : 0);
        if (optionalCurrentRoom.value()->getType() != destinationRoomType) visited.insert(currentRoomId);
        std::optional<size_t> optionalCurrentRoomUnvisitedValue;
        try {
            optionalCurrentRoomUnvisitedValue = unvisited.at(currentRoomId);
        } catch (std::out_of_range) {}
        unvisited.erase(currentRoomId);
        roomRightBefore = currentRoomId;

        // TODO: race condition
        for (size_t adjacentRoomId : optionalCurrentRoom.value()->getAdjacentRooms()) {
            if (visited.contains(adjacentRoomId)) continue;
            auto optionalAdjacentRoom = getRoom(adjacentRoomId);
            if (!optionalAdjacentRoom) return {
                std::move(roomNodes),
                std::move(visited),
                std::move(unvisited),
                std::nullopt,
            };
            roomNodes.insert_or_assign(adjacentRoomId, currentRoomSize + optionalAdjacentRoom.value()->getSize());
            unvisited.insert_or_assign(adjacentRoomId, optionalCurrentRoomUnvisitedValue ? optionalCurrentRoomUnvisitedValue.value() : adjacentRoomId);
        }


    } while (!unvisited.empty());

    return {
        std::move(roomNodes),
        std::move(visited),
        std::move(unvisited),
        nextRoom ? std::make_optional(nextRoom.value().id) : std::nullopt,
    };
}
