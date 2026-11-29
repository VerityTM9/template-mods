#include <Geode/Geode.hpp>
#include <Geode/modify/LevelTools.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <unordered_map>
#include <vector>

using namespace geode::prelude;

struct FullLevelInfo {
    int onlineID;
    int songID;
    std::string name;
    GJDifficulty difficulty;
    int stars;
};

static const std::unordered_map<int, FullLevelInfo> g_fullLevels = {
    { 1,  { 12260817,  500476, "Stereo Madness Full",  GJDifficulty::Hard,   4 } },
    { 2,  { 12561472,  522654, "Back On Track Full",   GJDifficulty::Hard,   5 } },
    { 3,  { 101889095, 523561, "Polargeist Full",      GJDifficulty::Harder, 6 } },
    { 4,  { 14276016,  498543, "Dry Out Full",         GJDifficulty::Harder, 7 } },
    { 5,  { 13161728,  404997, "Base After Base Full", GJDifficulty::Harder, 7 } },
    { 6,  { 13295025,  485351, "Cant Let Go Full",     GJDifficulty::Harder, 7 } },
    { 7,  { 102092758, 168734, "Jumper Full",          GJDifficulty::Harder, 7 } },
    { 8,  { 13773624,  291458, "Time Machine Full",    GJDifficulty::Insane, 8 } },
    { 9,  { 14703083,  529148, "Cycles Full",          GJDifficulty::Insane, 8 } },
    { 10, { 15478726,  516735, "xStep Full",           GJDifficulty::Insane, 9 } },
    { 11, { 19575186,  505816, "Clutterfunk Full",     GJDifficulty::Insane, 9 } },
    { 12, { 31420789,  354826, "ToE Full",             GJDifficulty::Insane, 9 } },
    { 13, { 41298282,  479319, "Electroman Adv Full",  GJDifficulty::Insane, 9 } },
    { 14, { 43837113,  396093, "Clubstep Full",        GJDifficulty::Demon,  10 } },
    { 15, { 62945274,  368392, "Electrodynamix Full",  GJDifficulty::Insane, 9 } },
    { 16, { 63271983,  568699, "Hexagon Force Full",   GJDifficulty::Insane, 9 } },
    { 17, { 54986155,  507560, "Blast Processing Full",GJDifficulty::Harder, 7 } },
    { 18, { 44451031,  790340, "ToE 2 Full",           GJDifficulty::Demon,  10 } },
    { 19, { 47959620,  675414, "Geometrical Dom Full", GJDifficulty::Insane, 8 } },
    { 20, { 19259076,  503731, "Deadlocked Full",      GJDifficulty::Demon,  10 } },
    { 21, { 46122741,  757266, "Fingerdash Full",      GJDifficulty::Insane, 8 } },
    { 22, { 100080980, 0,      "Dash Full",            GJDifficulty::Insane, 8 } }
};

static bool g_songsQueued = false;

// Автоматическая фоновая загрузка всех недостающих песен при входе в главное меню
class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        if (!g_songsQueued) {
            g_songsQueued = true;
            auto mdm = MusicDownloadManager::sharedState();
            int delayStep = 0;

            for (const auto& [id, info] : g_fullLevels) {
                if (info.songID > 0 && !mdm->isSongDownloaded(info.songID)) {
                    int songToDownload = info.songID;
                    // Скачиваем по одной песне каждые 3 секунды, чтобы не перегружать сеть
                    this->runAction(CCSequence::create(
                        CCDelayTime::create(2.0f + delayStep * 3.0f),
                        CCCallFunc::create(this, nullptr), // заглушка для совместимости
                        nullptr
                    ));
                    // Используем встроенный планировщик Geode
                    Loader::get()->queueInMainThread([songToDownload, delayStep]() {
                        auto action = CCSequence::create(
                            CCDelayTime::create(1.0f + delayStep * 3.0f),
                            CCCallFuncO::create(
                                MusicDownloadManager::sharedState(),
                                callfuncO_selector(MusicDownloadManager::downloadSong),
                                CCInteger::create(songToDownload)
                            ),
                            nullptr
                        );
                        if (auto scene = CCDirector::sharedDirector()->getRunningScene()) {
                            scene->runAction(action);
                        }
                    });
                    delayStep++;
                }
            }

            if (delayStep > 0) {
                Notification::create(
                    fmt::format("Downloading {} full songs in background...", delayStep),
                    NotificationIcon::Info
                )->show();
            }
        }

        return true;
    }
};

// Меняем названия, сложности и ID песен на карточках официальных уровней
class $modify(MyLevelTools, LevelTools) {
    static GJGameLevel* getLevel(int id, bool loaded) {
        auto level = LevelTools::getLevel(id, loaded);
        if (!level) return nullptr;

        auto it = g_fullLevels.find(id);
        if (it != g_fullLevels.end()) {
            level->m_levelName = it->second.name;
            level->m_difficulty = it->second.difficulty;
            level->m_stars = it->second.stars;
            if (it->second.songID > 0) {
                level->m_audioTrack = 0;
                level->m_songID = it->second.songID;
            }
            if (it->second.difficulty == GJDifficulty::Demon) {
                level->m_demon = 1;
            }
        }
        return level;
    }
};

// При нажатии на официальный уровень открываем его полную онлайн-версию
class $modify(MyLevelSelectLayer, LevelSelectLayer) {
    void onPlay(CCObject* sender) {
        int currentID = m_scrollLayer->m_page + 1;
        auto it = g_fullLevels.find(currentID);
        if (it != g_fullLevels.end()) {
            auto searchObj = GJSearchObject::create(SearchType::Search, std::to_string(it->second.onlineID));
            auto browserLayer = LevelBrowserLayer::scene(searchObj);
            CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.5f, browserLayer));
            return;
        }
        LevelSelectLayer::onPlay(sender);
    }
};
