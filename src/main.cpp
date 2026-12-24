#include "Ads.hpp"
#include "Paywall.hpp"

#include <Geode/modify/CCMenuItemSpriteExtra.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

static constexpr std::string_view FREE_UI[] = {
    "ModPopup", "ModSettingsPopup", "KeybindsPopup", "KeybindListPopup", "KeybindEditPopup",
    "DevListPopup", "SortPopup", "FiltersPopup", "ConfirmUninstallPopup", "ModtoberPopup",
    "QuickPopup", "MDPopup", "ColorPickPopup", "ProcessPopup",
};

static bool isFree(CCNode* node) {
    auto scene = CCScene::get();
    if (!scene || scene->getChildByID("ModsLayer")) return true;

    for (; node; node = node->getParent()) {
        // Keep pause usable
        if (typeinfo_cast<UILayer*>(node)) return true;
        if (std::string_view(node->getID()).starts_with("geode.loader/")) return true;

        auto name = getObjectName(node);
        if (auto pos = name.rfind(':'); pos != name.npos) name.remove_prefix(pos + 1);
        if (std::ranges::find(FREE_UI, name) != std::end(FREE_UI)) return true;
    }
    return false;
}

class $modify(CCMenuItemSpriteExtra) {
    void activate() {
        if (!m_bEnabled || isPaid() || !isOn() || Paywall::isOpen() || isFree(this)) {
            return CCMenuItemSpriteExtra::activate();
        }
        if (auto popup = Paywall::create(this)) popup->show();
        else CCMenuItemSpriteExtra::activate();
    }
};

class $modify(MoneyMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        if (isOn()) this->addBanner();
        if (!Mod::get()->getSavedValue<bool>("seen-disclaimer")) this->showInfo();
        return true;
    }

    void addBanner() {
        auto sprite = ButtonSprite::create(
            "AD: Go Ad-Free for only $9,999 a day!", "bigFont.fnt", "GJ_button_03.png", .5f
        );
        sprite->setScale(.45f);
        auto banner = Button::createWithNode(sprite, [](auto) { playAd(); });
        banner->setPosition({CCDirector::get()->getWinSize().width / 2.f, 10.f});
        banner->setZOrder(10);
        banner->setID("banner"_spr);
        this->addChild(banner);
    }

    void showInfo() {
        auto popup = createQuickPopup(
            "Disclaimer",
            "This mod is a <cy>parody</c>. Every price is fake and <cg>no real money is ever "
            "charged</c>. Never type in real payment info.\n"
            "The video ads are loud and have <cr>flashing colors</c>.\n"
            "Turn it off any time from the <cp>Geode</c> button, which always stays free.",
            "Turn Off", "I Agree", 400.f,
            [](auto, bool agree) {
                Mod::get()->setSavedValue("seen-disclaimer", true);
                if (!agree) Mod::get()->setSettingValue<bool>("enabled", false);
            },
            false
        );
        popup->m_scene = this;
        popup->show();
    }
};

class $modify(MoneyPlay, PlayLayer) {
    struct Fields {
        int m_deaths = 0;
    };

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        bool wasDead = player && player->m_isDead;
        PlayLayer::destroyPlayer(player, object);
        if (object == m_anticheatSpike) return;
        if (player && !wasDead && player->m_isDead) m_fields->m_deaths++;
    }

    void resetLevel() {
        PlayLayer::resetLevel();

        auto max = Mod::get()->getSettingValue<int64_t>("death-ads");
        if (!isOn() || max <= 0 || m_fields->m_deaths < max) return;
        m_fields->m_deaths = 0;

        queueInMainThread([self = Ref<PlayLayer>(this)] {
            if (PlayLayer::get() != self.data() || !self->isRunning()) return;
            if (!self->m_isPaused) self->pauseGame(false);
            playAd();
        });
    }
};

class $modify(EndLevelLayer) {
    void showLayer(bool instant) {
        EndLevelLayer::showLayer(instant);
        playAd();
    }
};
