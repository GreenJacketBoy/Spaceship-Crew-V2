#ifndef ENGINEERING_INTERACTION_HPP
#define ENGINEERING_INTERACTION_HPP

#include "interaction_identifier.hpp"
#include "interaction_template.hpp"
#include <cstddef>
#include <optional>
#include <string>

enum class EngineeringDetail {
    UNSPECIFIED,
    WATER_PIPES,
    RAPHAEL_GLUCKSMANN,
};

class EngineeringInteraction : public Interaction {
public:
    EngineeringInteraction(
        size_t room,
        size_t minimalEngineeringLevel, 
        size_t ticksUntilCompletion,
        EngineeringDetail detail
    );

    /** method to be called at each game tick */
    void tick() override;
    inline size_t getTicksUntilCompletion() const { return this->ticksUntilCompletion; }
    inline size_t getId() const override { return this->interactionIndentifier.getId(); }
    std::optional<const char *> getCrewMemberStatus(size_t crewMemberId) const override;
    std::optional<const char *> getRoomStatus(size_t crewMemberId) const override;
    inline bool isActive() const override { return this->active; }

private:
    InteractionIdentifier interactionIndentifier; // auto unique id for all Interactions without inheritance
    size_t roomId{};
    std::optional<size_t> engineerId{};
    size_t minimalEngineeringLevel{};
    size_t ticksUntilCompletion;
    EngineeringDetail detail{};
    std::string roomStatus;
    std::string engineerStatus;
    bool active{};

private:
    void setEngineer(size_t newEngineerId);
    void unsetEngineer();
    void engineerStatusUpdated();
    void roomStatusUpdated();
    void deleteInteraction();
};

#endif // !ENGINEERING_INTERACTION_HPP
