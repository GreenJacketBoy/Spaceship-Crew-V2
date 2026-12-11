#include "crew_member_status_updated_event.hpp"

void CrewMemberStatusUpdatedEvent::emitEvent(CrewMemberStatusUpdatedPayload &payload) {
    for (auto subscriber : this->subscribers) {
        subscriber->handleCrewMemberStatusUpdated(payload);
    }
}
