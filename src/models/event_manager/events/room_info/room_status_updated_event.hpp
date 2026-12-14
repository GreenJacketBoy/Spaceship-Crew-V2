#ifndef ROOM_STATUS_UPDATED_EVENT_HPP
#define ROOM_STATUS_UPDATED_EVENT_HPP

#include "event_template.hpp"

struct RoomStatusUpdatedPayload {
    const size_t roomId;
    const size_t interactionId;
};

class RoomStatusUpdatedSubscriber {
public: 
    virtual void handleRoomStatusUpdated(RoomStatusUpdatedPayload &payload) = 0;
};

class RoomStatusUpdatedEvent : public Event<RoomStatusUpdatedPayload, RoomStatusUpdatedSubscriber> {
public:
    void emitEvent(RoomStatusUpdatedPayload &payload) override;
};

#endif // !ROOM_STATUS_UPDATED_EVENT_HPP
