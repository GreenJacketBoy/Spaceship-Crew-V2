#include "engineering_interaction.hpp"
#include "crew_member_status_updated_event.hpp"
#include "game_state.hpp"
#include "get_crew_member.hpp"
#include "get_room.hpp"
#include "pathfind_next_room.hpp"
#include "skills_lookup.hpp"
#include <cassert>
#include <cstddef>
#include <optional>
#include <string>

EngineeringInteraction::EngineeringInteraction(
    size_t roomId,
    size_t minimalEngineeringLevel, 
    size_t ticksUntilCompletion,
    EngineeringDetail detail
) : roomId(roomId),
    minimalEngineeringLevel(minimalEngineeringLevel),
    ticksUntilCompletion(ticksUntilCompletion),
    detail(detail),
    active(true)
{
    auto optionalRoom = util::getRoom(this->roomId);
    if (!optionalRoom) return;
    optionalRoom.value()->getInteractions().insert(this->getId());
    this->roomStatus.assign("Awaiting Engineering work of level ").append(std::to_string(this->minimalEngineeringLevel));
    this->roomStatusUpdated();
}

// - if ticksUntilCompletion equals 0
//   - delete interaction
// - if no engineer is active
//   - find an engineer
// - if the engineer is at the room
//   - if doesn't require medbay or is in medbay
//     - repair
//     - decrement ticksUntilCompletion
// - else
//   - advance toward the room
void EngineeringInteraction::tick() {
    if (!this->active) return;
    if (this->ticksUntilCompletion == 0) {
        this->deleteInteraction(); // TODO: race condition
        return;
    }
    SkillsLookup *skillsLookup = GameState::getInstance().getSkillsLookup().get();
    if (!this->engineerId) {
        // TODO: race condition
        auto optionalEngineer = skillsLookup->getFreeCrewMember_EqualOrAbove(SkillType::ENGINEERING, this->minimalEngineeringLevel);
        if (optionalEngineer) {
            this->setEngineer(optionalEngineer.value()->getId());
        }
    }
    if (this->engineerId) {
        auto optionalEngineer = util::getCrewMember(this->engineerId.value());
        if (!optionalEngineer) {
            this->engineerId.reset();
            this->roomStatus.assign("Awaiting Engineering work of level ").append(std::to_string(this->minimalEngineeringLevel));
            this->roomStatusUpdated();
            return;
        }
        auto engineerRoom = optionalEngineer.value()->getAssociatedRooms().getCurrentRoom();
        if (engineerRoom == roomId) {
            this->ticksUntilCompletion--;
            this->engineerStatus.assign("Doing Engineering work of level ").append(std::to_string(this->minimalEngineeringLevel)).append(" on Room #").append(std::to_string(this->roomId)).append(" (").append(std::to_string(this->ticksUntilCompletion)).append(" ticks remaining)");
            this->engineerStatusUpdated();
            this->roomStatus.assign("Having Engineering work of level ").append(std::to_string(this->minimalEngineeringLevel)).append(" done on it by Crew Member #").append(std::to_string(this->engineerId.value())).append(" (").append(std::to_string(this->ticksUntilCompletion)).append(" ticks remaining)");
            this->roomStatusUpdated();
            return;
        }
        else {
            this->engineerStatus.assign("On the way to do Engineering work of level ").append(std::to_string(this->minimalEngineeringLevel)).append(" on Room #").append(std::to_string(this->roomId));
            this->engineerStatusUpdated();
            this->roomStatus.assign("Awaiting Engineering work of level ").append(std::to_string(this->minimalEngineeringLevel));
            this->roomStatusUpdated();
            auto nextRoomId = util::pathfind::nextRoom(engineerRoom.value(), roomId, {},{},{}).nextRoomId;
            if (nextRoomId) {
                CrewMemberMovedPayload healerPayload = {this->engineerId.value(), engineerRoom, nextRoomId.value()};
                GameState::getInstance().getEventManager()->getCrewMemberMovedEvent().emitEvent(healerPayload);
            }
        }
    }
}

std::optional<const char *> EngineeringInteraction::getCrewMemberStatus(size_t crewMemberId) const {
    if (this->active && this->engineerId == crewMemberId) return this->engineerStatus.c_str();
    return std::nullopt;
}

std::optional<const char *> EngineeringInteraction::getRoomStatus(size_t roomId) const {
    if (this->active && this->roomId == roomId) return this->roomStatus.c_str();
    return std::nullopt;
}

void EngineeringInteraction::setEngineer(size_t newEngineerId) {
    if (this->engineerId && this->engineerId.value() != newEngineerId) {
        this->unsetEngineer();
    }
    auto optionalEngineer = util::getCrewMember(newEngineerId);
    if (!optionalEngineer) return;
    optionalEngineer.value()->getInteractions().insert(this->getId());
    this->engineerId = newEngineerId;
}

void EngineeringInteraction::unsetEngineer() {
    auto optionalHealer = util::getCrewMember(this->engineerId);
    if (!optionalHealer) return;
    optionalHealer.value()->getInteractions().erase(this->getId());
    CrewMemberStatusUpdatedPayload payload = {this->engineerId.value(), this->getId()};
    GameState::getInstance().getEventManager()->getCrewMemberStatusUpdatedEvent().emitEvent(payload);
    this->engineerId.reset();
}

void EngineeringInteraction::roomStatusUpdated() {
    CrewMemberStatusUpdatedPayload payload = {this->roomId, this->getId()};
    GameState::getInstance().getEventManager()->getCrewMemberStatusUpdatedEvent().emitEvent(payload);
}

void EngineeringInteraction::engineerStatusUpdated() {
    if (!this->engineerId) return;
    CrewMemberStatusUpdatedPayload payload = {this->engineerId.value(), this->getId()};
    GameState::getInstance().getEventManager()->getCrewMemberStatusUpdatedEvent().emitEvent(payload);
}

void EngineeringInteraction::deleteInteraction() {
    this->unsetEngineer();
    auto optionalRoom = util::getRoom(this->roomId);
    if (optionalRoom) optionalRoom.value()->getInteractions().erase(this->getId());
    this->active = false;
    GameState::getInstance().getInteractionManager().get()->markInactive(this->getId());
}
