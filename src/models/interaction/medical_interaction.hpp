#ifndef MEDICAL_INTERACTION_HPP
#define MEDICAL_INTERACTION_HPP

#include "interaction_template.hpp"
#include <cstddef>
#include <optional>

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
    void tick();
    const auto &getTicksBeforeDeath() const { return ticksBeforeDeath; }
    
private:
    size_t injuredCrewMemberId{};
    size_t minimalMedicalLevel{};
    bool canMove{};
    bool isMedbayRequired{};
    std::optional<size_t> ticksBeforeDeath;
    Injury injury{};
    std::optional<size_t> healerCrewMemberId{};

private: 
    
};

#endif // !MEDICAL_INTERACTION_HPP
