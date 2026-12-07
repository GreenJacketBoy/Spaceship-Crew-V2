#ifndef AIRLOCK_HPP
#define AIRLOCK_HPP

#include "room_type.hpp"

class Airlock: public RoomType {
public: 
    Airlock() {
        this->type = RoomTypeEnum::AIRLOCK;
        this->name = "Airlock";
    }
    ~Airlock() override {}
};

#endif // !AIRLOCK_HPP