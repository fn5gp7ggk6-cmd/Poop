#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/OverlayManager.hpp>
#include <Geode/binding/FMODAudioEngine.hpp>
#include <Geode/binding/MusicDownloadManager.hpp>
#include <Geode/binding/SongInfoObject.hpp>

using namespace geode::prelude;

class SongHud : public CCNode {
    CCLabelBMFont* m_label = nullptr;

    bool init() override {
        if (!CCNode::init()) return false;

        m_label = CCLabelBMFont::create("", "chatFont.fnt");
        m_label->setAnchorPoint({0.f, 1.f});
        m_label->setPosition({45.f, CCDirector::get()->getWinSize().height - 8.f});
        m_label->setScale(0.6f);
        m_label->setOpacity(200);
        this->addChild(m_label);

        // Runs every frame, even while the level is paused
        CCScheduler::get()->scheduleSelector(
            schedule_selector(SongHud::refresh), this, 0.f, false
        );
        return true;
    }

    static std::string songName(std::string const& path) {
        auto slash = path.find_last_of("/\\");
        auto file = slash == std::string::npos ? path : path.substr(slash + 1);
        auto stem = file.substr(0, file.find_last_of('.'));

        // Downloaded songs are saved as <songID>.mp3 / .ogg
        bool numeric = !stem.empty() && stem.size() < 10 &&
            stem.find_first_not_of("0123456789") == std::string::npos;
        if (!numeric) return file;

        int id = std::stoi(stem);
        if (auto info = MusicDownloadManager::sharedState()->getSongInfoObject(id)) {
            return fmt::format("{} - {} (ID {})",
                std::string(info->m_songName),
                std::string(info->m_artistName), id);
        }
        return fmt::format("Song ID {}", id);
    }

    void refresh(float) {
        auto engine = FMODAudioEngine::get();
        std::string text;

        // GD music channels, as used by Song triggers
        for (int i = 0; i < 5; i++) {
            auto channel = engine->getActiveMusicChannel(i);
            if (!channel) continue;

            bool playing = false;
            if (channel->isPlaying(&playing) != FMOD_OK || !playing) continue;

            bool paused = false;
            channel->getPaused(&paused);

            std::string path = engine->getActiveMusic(i);
            text += fmt::format("Channel {}: {}\n{} ms{}\n",
                i, songName(path), engine->getMusicTimeMS(i),
                paused ? " (paused)" : "");
        }

        if (text.empty()) text = "No music playing";
        m_label->setString(text.c_str());
    }

public:
    static SongHud* create() {
        auto ret = new SongHud();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto overlay = OverlayManager::get();
        if (!overlay->getChildByID("song-hud"_spr)) {
            auto hud = SongHud::create();
            hud->setID("song-hud"_spr);
            overlay->addChild(hud);
        }
        return true;
    }
};
