#include "room_status_updated_event.hpp"

void RoomStatusUpdatedEvent::emitEvent(RoomStatusUpdatedPayload &payload) {
    for (auto subscriber : this->subscribers) {
        subscriber->handleRoomStatusUpdated(payload);
    }
}
