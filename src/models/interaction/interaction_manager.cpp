#include "interaction_manager.hpp"
#include "interaction_template.hpp"
#include <cstddef>
#include <memory>
#include <utility>

void InteractionManager::tick() {
    for (auto &interaction : this->interactionsToBeAdded) {
        if (!interaction) continue;
        this->activeInteractionsMap.insert({interaction->getId(), std::move(interaction)});
    }
    this->interactionsToBeAdded.clear();

    for (auto &[id, interaction] : this->activeInteractionsMap) {
        if (interaction) interaction.get()->tick();
    }

    for (size_t id : this->interactionIdsToBeRemoved) {
        this->activeInteractionsMap.erase(id);
    }
    this->interactionIdsToBeRemoved.clear();
}

void InteractionManager::markInactive(size_t interactionId) {
    this->interactionIdsToBeRemoved.push_back(interactionId);
}

void InteractionManager::addInteraction(std::unique_ptr<Interaction> &&interaction) {
    if (!interaction) return;
    this->interactionsToBeAdded.push_back(std::move(interaction));
}
