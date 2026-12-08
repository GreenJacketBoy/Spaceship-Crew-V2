#include "delete_interaction.hpp"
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
    injury(injury)
{}

void MedicalInteraction::tick() {
    // - if the injured can't move
    //   - find a healer
    // - else
    //   - dismiss healer
    //   - advance toward nearest medbay
    // - if the healer and the injured are in the same room
    //   - if doesn't require medbay or is in medbay
    //     - heal the injured and delete the interaction
    //   - else
    //     - if require medbay
    //       - advance toward nearest medbay
    //     - else
    //       - heal the injured and delete the interaction
    // - decrement ticksBeforeDeath
    if (this->ticksBeforeDeath && this->ticksBeforeDeath.value() == 0) {
        // TODO: delete interaction
        GameState::getInstance().getEventManager()->getCrewMemberDeletedEvent().deleteCrewMember(this->injuredCrewMemberId);
        return;
    }
    SkillsLookup *skillsLookup = GameState::getInstance().getSkillsLookup().get();
    if (this->canMove) {
        if (this->healerCrewMemberId) healerCrewMemberId = std::nullopt;
        auto injuredCrewMember = util::getCrewMember(this->injuredCrewMemberId);
        if (!injuredCrewMember) {
            util::deleteInteraction(this->getId()); // TODO: race condition
            return;
        }
        auto currentRoom = util::getRoom(injuredCrewMember.value()->getCurrentRoomId());
        if (currentRoom && currentRoom.value()->getType() == RoomTypeEnum::MEDBAY) {
            // TODO: heal the injured
            this->ticksBeforeDeath.reset();
            util::deleteInteraction(this->getId()); // TODO: race condition
            return;
        }
        // TODO: handle case where injured is not in a room
        auto nextRoomId = util::pathfind::nextRoom(injuredCrewMember.value()->getCurrentRoomId(), RoomTypeEnum::MEDBAY, {},{},{}).nextRoomId;
        if (nextRoomId) {
            auto injuredCrewMember = util::getCrewMember(this->injuredCrewMemberId);
            if (!injuredCrewMember) {
                util::deleteInteraction(this->getId()); // TODO: race condition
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
                this->healerCrewMemberId = optionalHealer.value()->getId();
            }
        }
        if (this->healerCrewMemberId) {
            auto optionalInjured = util::getCrewMember(this->injuredCrewMemberId);
            if (!optionalInjured) {
                util::deleteInteraction(this->getId()); // TODO: race condition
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
                        this->ticksBeforeDeath.reset();
                        this->healerCrewMemberId.reset();
                        util::deleteInteraction(this->getId()); // TODO: race condition
                        return;
                    }
                    else {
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
                    this->ticksBeforeDeath.reset();
                    this->healerCrewMemberId.reset();
                    util::deleteInteraction(this->getId()); // TODO: race condition
                    return;
                }
            }
            else {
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
