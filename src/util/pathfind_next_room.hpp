#ifndef PATHFIND_NEXT_ROOM
#define PATHFIND_NEXT_ROOM

#include "room_type.hpp"
#include <cstddef>
#include <optional>
#include <unordered_map>
#include <unordered_set>

namespace util {
    namespace pathfind {
        struct NextRoomReturnValue {
            std::unordered_map<size_t, size_t> &&roomNodes;
            std::unordered_set<size_t> &&visited;
            std::unordered_map<size_t, size_t> &&unvisited;
            std::optional<size_t> nextRoomId;
        };
        /** 
         * @param roomNodes should be an empty map, preferably with enough memory reserved to not need runtime allocations
         * @param visited should be an empty set, preferably with enough memory reserved to not need runtime allocations
         * @param unvisited an empty map associating unvisited room id to its original adjacent room
         * @return the two argument moved and the id of the next room to go to if it was found
         */
        NextRoomReturnValue nextRoom(size_t startRoomId, size_t destinationRoomId, std::unordered_map<size_t, size_t> &&roomNodes, std::unordered_set<size_t> &&visited, std::unordered_map<size_t, size_t> &&unvisited);
        NextRoomReturnValue nextRoom(size_t startRoomId, RoomTypeEnum destinationRoomId, std::unordered_map<size_t, size_t> &&roomNodes, std::unordered_set<size_t> &&visited, std::unordered_map<size_t, size_t> &&unvisited);
    }
}

#endif // !PATHFIND_NEXT_ROOM
