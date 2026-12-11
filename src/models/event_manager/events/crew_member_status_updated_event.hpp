#ifndef CREW_MEMBER_STATUS_UPDATED_EVENT_HPP
#define CREW_MEMBER_STATUS_UPDATED_EVENT_HPP

#include "event_template.hpp"

struct CrewMemberStatusUpdatedPayload {
    const size_t crewMemberId;
    const size_t interactionId;
};

class CrewMemberStatusUpdatedSubscriber {
public: 
    virtual void handleCrewMemberStatusUpdated(CrewMemberStatusUpdatedPayload &payload) = 0;
};

class CrewMemberStatusUpdatedEvent : public Event<CrewMemberStatusUpdatedPayload, CrewMemberStatusUpdatedSubscriber> {
public:
    void emitEvent(CrewMemberStatusUpdatedPayload &payload) override;
};

#endif // !CREW_MEMBER_STATUS_UPDATED_EVENT_HPP
