#ifndef MEDICAL_INTERACTION_HPP
#define MEDICAL_INTERACTION_HPP

#include "interaction_identifier.hpp"
#include "interaction_template.hpp"
#include <cstddef>
#include <optional>
#include <string>

enum class Injury {
    UNSPECIFIED,
    DEATH,
    RAPHAEL_GLUCKSMANN,
};

class MedicalInteraction : public Interaction {
public:
    MedicalInteraction(
        size_t injuredCrewMemberId,
        size_t minimalMedicalLevel, 
        bool canMove,
        bool isMedbayRequired,
        const std::optional<size_t> &ticksBeforeDeath,
        Injury injury
    );

    /** method to be called at each game tick */
    void tick() override;
    inline const auto &getTicksBeforeDeath() const { return ticksBeforeDeath; }
    inline size_t getId() const override { return this->interactionIndentifier.getId(); }
    std::optional<const char *> getCrewMemberStatus(size_t crewMemberId) const override;
    inline std::optional<const char *> getRoomStatus(size_t crewMemberId) const override { return std::nullopt; }
    inline bool isActive() const override { return this->active; }

private:
    InteractionIdentifier interactionIndentifier; // auto unique id for all Interactions without inheritance
    size_t injuredCrewMemberId{};
    size_t minimalMedicalLevel{};
    bool canMove{};
    bool isMedbayRequired{};
    std::optional<size_t> ticksBeforeDeath;
    Injury injury{};
    std::optional<size_t> healerCrewMemberId{};
    std::string healerStatus;
    std::string injuredStatus;
    bool active{};

private:
    void setHealer(size_t newHealerId);
    void unsetHealer();
    void injuredStatusUpdated();
    void healerStatusUpdated();
    void deleteInteraction();
};

#endif // !MEDICAL_INTERACTION_HPP
