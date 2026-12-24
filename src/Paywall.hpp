#pragma once

#include <Geode/Geode.hpp>

struct Offer {
    std::string name;
    std::string price;
};

class Paywall : public geode::Popup {
protected:
    geode::Ref<CCMenuItemSpriteExtra> m_item;

    bool init(CCMenuItemSpriteExtra* item, Offer const& offer);
    void unlock(bool ad);

public:
    static Paywall* create(CCMenuItemSpriteExtra* item);
    static bool isOpen();
};

bool isPaid();
