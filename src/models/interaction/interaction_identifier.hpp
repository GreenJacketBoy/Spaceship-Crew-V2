#ifndef INTERACTION_IDENTIFIER_HPP
#define INTERACTION_IDENTIFIER_HPP

#include <cstddef>

class InteractionIdentifier {
public:
    InteractionIdentifier() {
        this->id = next_id;
        this->next_id++;
    }
    InteractionIdentifier(const InteractionIdentifier&) = delete;

    inline size_t getId() const { return this->id; }

private:
    inline static size_t next_id = 0;
    size_t id{};
};

#endif // !INTERACTION_IDENTIFIER_HPP
