#include "Paywall.hpp"
#include "Ads.hpp"

#include <Geode/utils/random.hpp>

using namespace geode::prelude;

static bool s_paid = false;

struct FrameOffer {
    char const* frame;
    char const* name;
    char const* price;
};

static constexpr FrameOffer FRAMES[] = {
    {"GJ_garageBtn_001.png", "Change Your Icon", "$1,000"},
    {"GJ_playBtn_001.png", "Play The Game", "$499.99"},
    {"GJ_creatorBtn_001.png", "Creator Access", "$2,500"},
    {"GJ_achBtn_001.png", "View Achievements", "$79.99"},
    {"GJ_optionsBtn_001.png", "Open Settings", "$149.99"},
    {"GJ_statsBtn_001.png", "Look At Your Stats", "$89.99"},
    {"GJ_ngBtn_001.png", "Newgrounds Pass", "$59.99"},
    {"GJ_arrow_01_001.png", "Go Back", "$24.99"},
    {"GJ_arrow_02_001.png", "Next Page", "$14.99"},
    {"GJ_arrow_03_001.png", "Go Back", "$24.99"},
    {"GJ_closeBtn_001.png", "Close This Window", "$39.99"},
    {"GJ_playBtn2_001.png", "Play This Level", "$299.99"},
    {"GJ_replayBtn_001.png", "One More Attempt", "$9.99"},
    {"GJ_menuBtn_001.png", "Return To Menu", "$49.99"},
    {"GJ_practiceBtn_001.png", "Practice Mode Pro", "$199.99"},
    {"GJ_normalBtn_001.png", "Leave Practice Mode", "$219.99"},
    {"GJ_likeBtn_001.png", "Have An Opinion", "$4.99"},
    {"GJ_infoIcon_001.png", "Information", "$19.99"},
    {"GJ_searchBtn_001.png", "Search Engine License", "$349.99"},
    {"GJ_deleteBtn_001.png", "Delete Stuff", "$69.99"},
};

static constexpr char const* PRICES[] = {
    "$9.99", "$49.99", "$99.99", "$249.99", "$499.99", "$1,000", "$4,999", "$12,000",
};

static constexpr char const* TERMS[] = {
    "Includes one (1) tap. Next tap sold separately.",
    "Best value! 0% of players choose this plan.",
    "Limited time offer. Price goes up tomorrow.",
    "Buttons are a Premium Plus Ultra feature.",
    "Your free trial of tapping has ended.",
    "Tax, tip and button maintenance not included.",
};

template <size_t N>
static char const* pick(char const* const (&list)[N]) {
    return list[utils::random::generate<size_t>(0, N)];
}

template <class T>
static bool isInside(CCNode* node) {
    for (; node; node = node->getParent()) {
        if (typeinfo_cast<T*>(node)) return true;
    }
    return false;
}

static std::string getText(CCNode* node) {
    auto label = findFirstChildRecursive<CCLabelBMFont>(node, [](CCLabelBMFont* label) {
        auto str = label->getString();
        return str && *str;
    });
    return label ? label->getString() : "";
}

static Offer getOffer(CCMenuItemSpriteExtra* item) {
    for (auto const& offer : FRAMES) {
        if (isSpriteFrameName(item, offer.frame)) return {offer.name, offer.price};
    }
    if (isInside<GJGarageLayer>(item)) return {"Change Your Icon", "$1,000"};
    if (typeinfo_cast<CCMenuItemToggler*>(item->getParent())) {
        return {"Flip This Switch", pick(PRICES)};
    }

    auto text = getText(item);
    if (!text.empty() && text.size() <= 24) {
        return {fmt::format("\"{}\" Button", text), pick(PRICES)};
    }
    return {"Premium Button", pick(PRICES)};
}

static void tapItem(Ref<CCMenuItemSpriteExtra> const& item) {
    if (!item->isRunning()) return;
    s_paid = true;
    item->activate();
    s_paid = false;
}

bool isPaid() {
    return s_paid;
}

bool Paywall::isOpen() {
    auto scene = CCScene::get();
    return scene && scene->getChildByID("paywall"_spr);
}

Paywall* Paywall::create(CCMenuItemSpriteExtra* item) {
    auto ret = new Paywall();
    if (ret->init(item, getOffer(item))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool Paywall::init(CCMenuItemSpriteExtra* item, Offer const& offer) {
    if (!Popup::init(340.f, 210.f, "GJ_square02.png")) return false;

    m_item = item;
    this->setID("paywall"_spr);
    this->setTitle("Premium Feature", "goldFont.fnt", .8f, 22.f);

    auto name = Label::create(offer.name, "bigFont.fnt");
    name->setLimitLabelWidth(300.f, .65f, .1f);
    m_mainLayer->addChildAtPosition(name, Anchor::Center, {0.f, 42.f});

    auto price = Label::create(offer.price, "goldFont.fnt");
    price->setScale(1.2f);
    m_mainLayer->addChildAtPosition(price, Anchor::Center, {0.f, 8.f});

    auto terms = Label::create(pick(TERMS), "chatFont.fnt");
    terms->setLimitLabelWidth(310.f, .7f, .1f);
    m_mainLayer->addChildAtPosition(terms, Anchor::Center, {0.f, -22.f});

    auto pay = Button::createWithNode(
        ButtonSprite::create(
            fmt::format("Pay {}", offer.price).c_str(), "goldFont.fnt", "GJ_button_01.png", .8f
        ),
        [this](auto) { this->unlock(false); }
    );
    pay->setID("pay-button"_spr);
    m_mainLayer->addChildAtPosition(pay, Anchor::Bottom, {-75.f, 40.f});

    auto watch = Button::createWithNode(
        ButtonSprite::create("Watch Ad", "goldFont.fnt", "GJ_button_02.png", .8f),
        [this](auto) { this->unlock(true); }
    );
    watch->setID("ad-button"_spr);
    m_mainLayer->addChildAtPosition(watch, Anchor::Bottom, {85.f, 40.f});

    return true;
}

void Paywall::unlock(bool ad) {
    auto item = m_item;
    this->onClose(nullptr);

    queueInMainThread([item, ad] {
        if (ad) playAd([item] { tapItem(item); });
        else tapItem(item);
    });
}
