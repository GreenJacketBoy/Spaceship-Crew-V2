#include "selected_crew_member_id.hpp"
#include "status_crew_member_details_model.hpp"
#include "get_crew_member.hpp"
#include "at_index.hpp"
#include "get_interaction.hpp"
#include "game_state.hpp"
#include <cstddef>
#include <optional>
#include <qvariant.h>

int StatusCrewMemberDetailsModel::rowCount(const QModelIndex &parent) const {
    auto optionalCrewMember = util::getCrewMember(util::selectedCrewMemberId());
    if (!optionalCrewMember) return 0;

    return optionalCrewMember.value()->getConstInteractions().size();
}

QVariant StatusCrewMemberDetailsModel::data(const QModelIndex &index, int role) const {
    if (role != StatusRole) return QVariant();
    auto optionalCrewMember = util::getCrewMember(util::selectedCrewMemberId());
    if (!optionalCrewMember) return QVariant();

    const auto &interactionsStatus = optionalCrewMember.value()->getConstInteractions();
    auto optionalInteractionId = util::atIndex<size_t>(interactionsStatus, index.row());
    if (!optionalInteractionId) return QVariant();

    auto optionalInteraction = util::getConstInteraction(*optionalInteractionId.value());
    if (!optionalInteraction) return QVariant();

    auto optionalStatus = optionalInteraction.value()->getCrewMemberStatus(optionalCrewMember.value()->getId());
    if (!optionalStatus) return QVariant();

    return QVariant(optionalStatus.value());
}

QHash<int, QByteArray> StatusCrewMemberDetailsModel::roleNames() const {
    return {
        { StatusRole, "status"},
    };
}

void StatusCrewMemberDetailsModel::handleCrewMemberSelected(size_t &crewMemberId) {
    this->layoutAboutToBeChanged();
    this->changePersistentIndex(this->index(0, 0), this->index(this->rowCount()-1, 0));
    this->layoutChanged();
}

void StatusCrewMemberDetailsModel::handleCrewMemberStatusUpdated(CrewMemberStatusUpdatedPayload &payload) {
    this->layoutAboutToBeChanged();
    this->changePersistentIndex(this->index(0, 0), this->index(this->rowCount()-1, 0));
    this->layoutChanged();
}


void StatusCrewMemberDetailsModel::triggerSubscriptions() {
    GameState::getInstance().getEventManager()->getCrewMemberSelectedEvent().subscribe(*this);
    GameState::getInstance().getEventManager()->getCrewMemberStatusUpdatedEvent().subscribe(*this);
}
