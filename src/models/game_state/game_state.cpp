#include "game_state.hpp"
#include <qlogging.h>

void GameState::triggerSubscriptions() {
    auto &events = this->eventManager;
    if (!events) return;

    if (this->roomListModel) this->roomListModel->triggerSubscriptions();
    if (this->addAdjacentRoomModel) this->addAdjacentRoomModel->triggerSubscriptions();
    if (this->crewListModel) this->crewListModel->triggerSubscriptions();
    if (this->adjacentRoomListRoomDetailsModel) this->adjacentRoomListRoomDetailsModel->triggerSubscriptions();
    if (this->currentRoomModel) this->currentRoomModel->triggerSubscriptions();
    if (this->crewMemberInRoomDetailsModel) this->crewMemberInRoomDetailsModel->triggerSubscriptions();
    if (this->infoRoomDetailsMap) this->infoRoomDetailsMap->triggerSubscriptions();
    // if (this->selectedEntitiesMap) this->selectedEntitiesMap->triggerSubscriptions();
    if (this->nextImmediateRoomsCrewMemberDetailsModel) this->nextImmediateRoomsCrewMemberDetailsModel->triggerSubscriptions();
    if (this->skillsCrewMemberDetailsModel) this->skillsCrewMemberDetailsModel->triggerSubscriptions();
    if (this->infoCrewMemberDetailsMap) this->infoCrewMemberDetailsMap->triggerSubscriptions();
    if (this->editInfoCrewMemberDetailsMap) this->editInfoCrewMemberDetailsMap->triggerSubscriptions();
    if (this->editCurrentRoomModel) this->editCurrentRoomModel->triggerSubscriptions();
    if (this->editInfoRoomDetailsMap) this->editInfoRoomDetailsMap->triggerSubscriptions();
    if (this->crewMemberDetailsAddSkillMap) this->crewMemberDetailsAddSkillMap->triggerSubscriptions();
    if (this->roomDetailsEditAdjacentRoomsMap) this->roomDetailsEditAdjacentRoomsMap->triggerSubscriptions();
    // if (this->skillsLookup) this->skillsLookup->triggerSubscriptions();
    if (this->statusCrewMemberDetailsModel) this->statusCrewMemberDetailsModel->triggerSubscriptions();
    if (this->statusRoomDetailsModel) this->statusRoomDetailsModel->triggerSubscriptions();
}
