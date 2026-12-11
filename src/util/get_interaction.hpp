#ifndef GET_INTERACTION_HPP
#define GET_INTERACTION_HPP

#include "game_state.hpp"
#include "interaction_template.hpp"
#include <cstddef>
#include <memory>
#include <optional>

namespace util {
    inline std::optional<const Interaction *> getConstInteraction(size_t interactionId) noexcept {
        try {
            return GameState::getInstance().getInteractionManager()->getConstActiveInteractions().at(interactionId).get();
        } catch (std::out_of_range) {
            return std::nullopt;
        }
    }
}

#endif // !GET_INTERACTION_HPP
