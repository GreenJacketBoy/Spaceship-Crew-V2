#ifndef INTERACTION_TEMPLATE_HPP
#define INTERACTION_TEMPLATE_HPP

#include "tickable.hpp"
#include <cstddef>

class Interaction : public Tickable {
public:
    virtual size_t getId() const = 0;
    virtual ~Interaction() {};
};

#endif // !INTERACTION_TEMPLATE_HPP
