#ifndef INTERACTION_MANAGER_HPP
#define INTERACTION_MANAGER_HPP

#include "interaction_template.hpp"
#include "tickable.hpp"
#include <cstddef>
#include <memory>
#include <unordered_map>
#include <vector>

class MedicalInteraction;

class InteractionManager : public Tickable {
public:
    void tick() override;
    void markInactive(size_t interactionId);
    inline const auto &getConstActiveInteractions() const { return this->activeInteractionsMap; }
    size_t addInteraction(std::unique_ptr<Interaction> &&interaction);

private:
    std::unordered_map<size_t, std::unique_ptr<Interaction>> activeInteractionsMap;
    std::vector<std::unique_ptr<Interaction>> interactionsToBeAdded;
    std::vector<size_t> interactionIdsToBeRemoved;
};

#endif // !INTERACTION_MANAGER_HPP
