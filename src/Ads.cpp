#include "Ads.hpp"
#include "AdView.hpp"

using namespace geode::prelude;

static bool s_playing = false;

static FMOD::ChannelGroup* getMaster() {
    FMOD::ChannelGroup* group = nullptr;
    auto engine = FMODAudioEngine::sharedEngine();
    if (engine && engine->m_system) engine->m_system->getMasterChannelGroup(&group);
    return group;
}

bool isOn() {
    return Mod::get()->getSettingValue<bool>("enabled");
}

void playAd(std::function<void()> done) {
    auto mod = Mod::get();
    if (s_playing || !isOn() || !mod->getSettingValue<bool>("video-ads")) {
        if (done) done();
        return;
    }

    auto master = getMaster();
    bool muted = false;
    if (master) {
        master->getPaused(&muted);
        master->setPaused(true);
    }
    auto unmute = [master, muted] {
        if (master && !muted) master->setPaused(false);
    };

    auto path = fmt::format("{}/ad.mp4", mod->getResourcesDir());
    auto skip = static_cast<int>(mod->getSettingValue<int64_t>("skip-time"));

    s_playing = true;
    bool shown = showVideo(path, skip, [unmute, done] {
        queueInMainThread([unmute, done] {
            s_playing = false;
            unmute();
            if (done) done();
        });
    });

    if (!shown) {
        log::warn("Could not show the ad video");
        s_playing = false;
        unmute();
        if (done) done();
    }
}
