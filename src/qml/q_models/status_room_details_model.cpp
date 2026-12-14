#include "get_room.hpp"
#include "status_room_details_model.hpp"
#include "at_index.hpp"
#include "get_interaction.hpp"
#include "game_state.hpp"
#include "selected_room_id.hpp"
#include <cstddef>
#include <optional>
#include <qvariant.h>

int StatusRoomDetailsModel::rowCount(const QModelIndex &parent) const {
    auto optionalRoom = util::getRoom(util::selectedRoomId());
    if (!optionalRoom) return 0;

    return optionalRoom.value()->getConstInteractions().size();
}

QVariant StatusRoomDetailsModel::data(const QModelIndex &index, int role) const {
    if (role != StatusRole) return QVariant();
    auto optionalRoom = util::getRoom(util::selectedRoomId());
    if (!optionalRoom) return QVariant();

    const auto &interactionsStatus = optionalRoom.value()->getConstInteractions();
    auto optionalInteractionId = util::atIndex<size_t>(interactionsStatus, index.row());
    if (!optionalInteractionId) return QVariant();

    auto optionalInteraction = util::getConstInteraction(*optionalInteractionId.value());
    if (!optionalInteraction) return QVariant();

    auto optionalStatus = optionalInteraction.value()->getRoomStatus(optionalRoom.value()->getId());
    if (!optionalStatus) return QVariant();

    return QVariant(optionalStatus.value());
}

QHash<int, QByteArray> StatusRoomDetailsModel::roleNames() const {
    return {
        { StatusRole, "status"},
    };
}

void StatusRoomDetailsModel::handleRoomSelected(size_t &crewMemberId) {
    this->layoutAboutToBeChanged();
    this->changePersistentIndex(this->index(0, 0), this->index(this->rowCount()-1, 0));
    this->layoutChanged();
}

void StatusRoomDetailsModel::handleRoomStatusUpdated(RoomStatusUpdatedPayload &payload) {
    this->layoutAboutToBeChanged();
    this->changePersistentIndex(this->index(0, 0), this->index(this->rowCount()-1, 0));
    this->layoutChanged();
}


void StatusRoomDetailsModel::triggerSubscriptions() {
    GameState::getInstance().getEventManager()->getRoomSelectedEvent().subscribe(*this);
    GameState::getInstance().getEventManager()->getRoomStatusUpdatedEvent().subscribe(*this);
}
