#ifndef INTERACTION_TEMPLATE_HPP
#define INTERACTION_TEMPLATE_HPP

#include "tickable.hpp"
#include <cstddef>
#include <optional>

class Interaction : public Tickable {
public:
    virtual size_t getId() const = 0;
    virtual bool isActive() const = 0;
    virtual std::optional<const char *> getCrewMemberStatus(size_t crewMemberId) const = 0;
    virtual std::optional<const char *> getRoomStatus(size_t crewMemberId) const = 0;
    virtual ~Interaction() {};
};

#endif // !INTERACTION_TEMPLATE_HPP
