#include "game_state.hpp"
#include "interaction_identifier.hpp"
#include "interaction_manager.hpp"
#include "interaction_template.hpp"
#include <cstddef>
#include <gtest/gtest.h>
#include <memory>

class TestInteraction : public Interaction {
public:
    inline void tick() override { ticks++; };
    inline size_t getId() const override { return interactionIdentifier.getId(); };
    inline size_t getTicks() {return ticks;}

protected:
    InteractionIdentifier interactionIdentifier;
    size_t ticks = 0;
};

TEST(InteractionManager, TestInteractionAddingAndRemoving) {
    const auto &interactionManager = GameState::getInstance().getInteractionManager();
    const auto &activeInteractions = interactionManager->getConstActiveInteractions();
    ASSERT_TRUE(activeInteractions.empty());

    interactionManager->addInteraction(std::make_unique<TestInteraction>());
    ASSERT_TRUE(activeInteractions.empty());
    interactionManager->tick();
    ASSERT_DOUBLE_EQ(activeInteractions.size(), 1);
    ASSERT_DOUBLE_EQ(activeInteractions.cbegin()->first, static_cast<TestInteraction*>(activeInteractions.at(activeInteractions.cbegin()->first).get())->getId());
    ASSERT_DOUBLE_EQ(static_cast<TestInteraction*>(activeInteractions.at(activeInteractions.cbegin()->first).get())->getTicks(), 1);

    interactionManager->markInactive(activeInteractions.cbegin()->first);
    ASSERT_DOUBLE_EQ(activeInteractions.size(), 1);
    interactionManager->tick();
    ASSERT_TRUE(activeInteractions.empty());
}

class TestInteractionDeleteMidTick : public TestInteraction {
public:
    inline void tick() override { GameState::getInstance().getInteractionManager()->markInactive(this->getId()); };
};

TEST(InteractionManager, TestInteractionAddingAndRemovingMidTick) {
    const auto &interactionManager = GameState::getInstance().getInteractionManager();
    const auto &activeInteractions = interactionManager->getConstActiveInteractions();
    ASSERT_TRUE(activeInteractions.empty());

    interactionManager->addInteraction(std::make_unique<TestInteractionDeleteMidTick>());
    ASSERT_TRUE(activeInteractions.empty());
    interactionManager->tick();
    ASSERT_TRUE(activeInteractions.empty());
}
