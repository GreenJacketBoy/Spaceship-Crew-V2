#ifndef TICKABLE_HPP
#define TICKABLE_HPP

class Tickable {
public:
    /** method to be called at each game tick */
    virtual void tick() = 0;
};

#endif // !TICKABLE_HPP
