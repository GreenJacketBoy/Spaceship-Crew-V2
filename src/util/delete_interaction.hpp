#ifndef DELETE_INTERACTION_HPP
#define DELETE_INTERACTION_HPP

#include "game_state.hpp"
#include <cstddef>
#include <memory>

namespace util {
    inline void deleteInteraction(size_t interactionId) {
        GameState::getInstance().getInteractionManager().get()->markInactive(interactionId);
    }
}

#endif // !DELETE_INTERACTION_HPP
