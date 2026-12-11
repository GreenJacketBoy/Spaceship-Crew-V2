#include "crew_member_status_updated_event.hpp"
#include "medical_interaction.hpp"
#include "crew_member_moved_event.hpp"
#include "game_state.hpp"
#include "get_crew_member.hpp"
#include "get_room.hpp"
#include "pathfind_next_room.hpp"
#include "room_type.hpp"
#include "skill.hpp"
#include "skills_lookup.hpp"
#include <cassert>
#include <cstddef>
#include <optional>
#include <string>

#define LARGEST_STRING_SIZE 1

MedicalInteraction::MedicalInteraction(
    size_t injuredCrewMemberId,
    size_t minimalMedicalLevel, 
    bool canMove,
    bool isMedbayRequired,
    const std::optional<size_t> &ticksBeforeDeath,
    Injury injury
) : injuredCrewMemberId(injuredCrewMemberId),
    minimalMedicalLevel(minimalMedicalLevel),
    canMove(canMove),
    isMedbayRequired(isMedbayRequired),
    ticksBeforeDeath(ticksBeforeDeath),
    injury(injury),
    active(true)
{
    auto optionalInjured = util::getCrewMember(this->injuredCrewMemberId);
    if (!optionalInjured) return;
    optionalInjured.value()->getInteractions().insert(this->getId());
    CrewMemberStatusUpdatedPayload payload = {this->injuredCrewMemberId, this->getId()};
    GameState::getInstance().getEventManager()->getCrewMemberStatusUpdatedEvent().emitEvent(payload);
    if (this->canMove) this->injuredStatus.assign("Going to nearest Medbay; Requires level ").append(std::to_string(this->minimalMedicalLevel)).append(" medical assistance");
    else this->injuredStatus.assign("Unable to move, awaiting help; Requires level ").append(std::to_string(this->minimalMedicalLevel)).append(" medical assistance");
    this->injuredStatusUpdated();
}

// - if the injured can move
//   - dismiss healer
//   - advance toward nearest medbay
//   - if already at medbay
//     - heal the injured and delete the interaction
// - else if no healer is active
//   - find a healer
// - if the healer and the injured are in the same room
//   - if doesn't require medbay or is in medbay
//     - heal the injured and delete the interaction
//   - else 
//     - healer carry injured toward the nearest medbay
// - else
//   - advance healer toward injured
// - decrement ticksBeforeDeath
void MedicalInteraction::tick() {
    if (!this->active) return;
    if (this->ticksBeforeDeath && this->ticksBeforeDeath.value() == 0) {
        GameState::getInstance().getEventManager()->getCrewMemberDeletedEvent().deleteCrewMember(this->injuredCrewMemberId);
        this->deleteInteraction(); // TODO: race condition
        return;
    }
    SkillsLookup *skillsLookup = GameState::getInstance().getSkillsLookup().get();
    if (this->canMove) {
        if (this->healerCrewMemberId) healerCrewMemberId = std::nullopt;
        auto injuredCrewMember = util::getCrewMember(this->injuredCrewMemberId);
        if (!injuredCrewMember) {
            this->deleteInteraction(); // TODO: race condition
            return;
        }
        auto currentRoom = util::getRoom(injuredCrewMember.value()->getCurrentRoomId());
        if (currentRoom && currentRoom.value()->getType() == RoomTypeEnum::MEDBAY) {
            // TODO: heal the injured
            this->deleteInteraction(); // TODO: race condition
            return;
        }
        auto nextRoomId = util::pathfind::nextRoom(injuredCrewMember.value()->getCurrentRoomId(), RoomTypeEnum::MEDBAY, {},{},{}).nextRoomId;
        if (nextRoomId) {
            auto injuredCrewMember = util::getCrewMember(this->injuredCrewMemberId);
            if (!injuredCrewMember) {
                this->deleteInteraction(); // TODO: race condition
                return;
            }
            CrewMemberMovedPayload payload = {this->injuredCrewMemberId, injuredCrewMember.value()->getCurrentRoomId(), nextRoomId.value()};
            GameState::getInstance().getEventManager()->getCrewMemberMovedEvent().emitEvent(payload);
        }
    }
    else {
        if (!this->healerCrewMemberId) {
            // TODO: race condition
            auto optionalHealer = skillsLookup->getFreeCrewMember_EqualOrAbove(SkillType::MEDICAL, this->minimalMedicalLevel);
            if (optionalHealer) {
                this->setHealer(optionalHealer.value()->getId());
            }
        }
        if (this->healerCrewMemberId) {
            auto optionalInjured = util::getCrewMember(this->injuredCrewMemberId);
            if (!optionalInjured) {
                this->deleteInteraction(); // TODO: race condition
                return;
            }
            auto optionalHealer = util::getCrewMember(this->healerCrewMemberId.value());
            if (!optionalHealer) {
                if (this->ticksBeforeDeath) ticksBeforeDeath.value()--;
                this->healerCrewMemberId.reset();
                return;
            }
            auto healerRoom = optionalHealer.value()->getAssociatedRooms().getCurrentRoom();
            auto injuredRoom = optionalInjured.value()->getAssociatedRooms().getCurrentRoom();
            if (healerRoom == injuredRoom) {
                if (this->isMedbayRequired) {
                    auto optionalHealerRoom = util::getRoom(injuredRoom);
                    if (healerRoom && !optionalHealerRoom) {
                        if (this->ticksBeforeDeath) ticksBeforeDeath.value()--;
                        return;
                    }
                    if (healerRoom && optionalHealerRoom.value()->getType() == RoomTypeEnum::MEDBAY) {
                        // TODO: heal the injured
                        this->deleteInteraction(); // TODO: race condition
                        return;
                    }
                    else {
                        this->healerStatus.assign("Carrying Crew Member #").append(std::to_string(this->injuredCrewMemberId)).append(" to nearest Medbay");
                        this->healerStatusUpdated();
                        this->injuredStatus.assign("Getting carried by Crew Member #").append(std::to_string(this->healerCrewMemberId.value())).append(" to nearest Medbay; Requires level 5 medical assistance");
                        this->injuredStatusUpdated();
                        auto nextRoomId = util::pathfind::nextRoom(healerRoom, RoomTypeEnum::MEDBAY, {},{},{}).nextRoomId;
                        if (nextRoomId) {
                            CrewMemberMovedPayload injuredPayload = {this->injuredCrewMemberId, injuredRoom, nextRoomId.value()};
                            GameState::getInstance().getEventManager()->getCrewMemberMovedEvent().emitEvent(injuredPayload);
                            assert(this->healerCrewMemberId);
                            CrewMemberMovedPayload healerPayload = {this->healerCrewMemberId.value(), healerRoom, nextRoomId.value()};
                            GameState::getInstance().getEventManager()->getCrewMemberMovedEvent().emitEvent(healerPayload);
                        }
                    }
                }
                else {
                    // TODO: heal the injured
                    this->deleteInteraction(); // TODO: race condition
                    return;
                }
            }
            else {
                this->healerStatus.assign("On the way to heal Crew Member #").append(std::to_string(this->injuredCrewMemberId));
                this->healerStatusUpdated();
                auto nextRoomId = util::pathfind::nextRoom(healerRoom, injuredRoom, {},{},{}).nextRoomId;
                if (nextRoomId) {
                    CrewMemberMovedPayload payload = {this->healerCrewMemberId.value(), healerRoom, nextRoomId.value()};
                    GameState::getInstance().getEventManager()->getCrewMemberMovedEvent().emitEvent(payload);
                }
            }
        }
    }

    if (this->ticksBeforeDeath) ticksBeforeDeath.value()--;
}

std::optional<const char *> MedicalInteraction::getCrewMemberStatus(size_t crewMemberId) const {
    if (!this->active) return std::nullopt;
    if (this->injuredCrewMemberId == crewMemberId) return this->injuredStatus.c_str();
    if (this->healerCrewMemberId == crewMemberId) return this->healerStatus.c_str();
    return std::nullopt;
}

void MedicalInteraction::setHealer(size_t newHealerId) {
    if (this->healerCrewMemberId && this->healerCrewMemberId.value() != newHealerId) {
        this->unsetHealer();
    }
    auto optionalHealer = util::getCrewMember(newHealerId);
    if (!optionalHealer) return;
    optionalHealer.value()->getInteractions().insert(this->getId());
    CrewMemberStatusUpdatedPayload payload = {newHealerId, this->getId()};
    GameState::getInstance().getEventManager()->getCrewMemberStatusUpdatedEvent().emitEvent(payload);
    this->healerCrewMemberId = newHealerId;
}

void MedicalInteraction::unsetHealer() {
    auto optionalHealer = util::getCrewMember(this->healerCrewMemberId);
    if (!optionalHealer) return;
    optionalHealer.value()->getInteractions().erase(this->getId());
    CrewMemberStatusUpdatedPayload payload = {this->healerCrewMemberId.value(), this->getId()};
    GameState::getInstance().getEventManager()->getCrewMemberStatusUpdatedEvent().emitEvent(payload);
    this->healerCrewMemberId.reset();
}

void MedicalInteraction::injuredStatusUpdated() {
    CrewMemberStatusUpdatedPayload payload = {this->injuredCrewMemberId, this->getId()};
    GameState::getInstance().getEventManager()->getCrewMemberStatusUpdatedEvent().emitEvent(payload);
}

void MedicalInteraction::healerStatusUpdated() {
    if (!this->healerCrewMemberId) return;
    CrewMemberStatusUpdatedPayload payload = {this->healerCrewMemberId.value(), this->getId()};
    GameState::getInstance().getEventManager()->getCrewMemberStatusUpdatedEvent().emitEvent(payload);
}

void MedicalInteraction::deleteInteraction() {
    this->unsetHealer();
    auto optionalInjured = util::getCrewMember(this->injuredCrewMemberId);
    if (optionalInjured) optionalInjured.value()->getInteractions().erase(this->getId());
    this->ticksBeforeDeath.reset();
    this->active = false;
    GameState::getInstance().getInteractionManager().get()->markInactive(this->getId());
}
