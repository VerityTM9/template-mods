#include <Geode/Geode.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/utils/web.hpp>
#include <sstream>

using namespace geode::prelude;

struct CollabMember {
    std::string name = "";
    bool isOwner = false;
    bool isCreator = false;
    bool isDecoration = false;
    bool isTester = false;
};

class PlayerSearchPopup : public geode::Popup {
protected:
    std::function<void(std::string const&)> m_onSelectPlayer;
    TextInput* m_searchInput = nullptr;
    CCNode* m_resultsContainer = nullptr;
    async::TaskHolder<web::WebResponse> m_webListener;

    bool init(std::function<void(std::string const&)> onSelect) {
        if (!Popup::init(360.f, 250.f)) return false;

        m_onSelectPlayer = std::move(onSelect);
        this->setTitle("Find Players");

        m_searchInput = TextInput::create(220.f, "Search player nickname...");
        m_searchInput->setScale(0.75f);
        m_searchInput->setPosition({145.f, 195.f});
        m_mainLayer->addChild(m_searchInput);

        auto searchBtnSpr = ButtonSprite::create("Search", "goldFont.fnt", "GJ_button_01.png", 0.65f);
        auto searchBtn = CCMenuItemSpriteExtra::create(searchBtnSpr, this, menu_selector(PlayerSearchPopup::onSearch));
        searchBtn->setPosition({290.f, 195.f});
        m_buttonMenu->addChild(searchBtn);

        m_resultsContainer = CCNode::create();
        m_resultsContainer->setPosition({180.f, 100.f});
        m_mainLayer->addChild(m_resultsContainer);

        fetchPlayers("");
        return true;
    }

    void onSearch(CCObject*) {
        fetchPlayers(m_searchInput->getString());
    }
    void fetchPlayers(std::string const& query) {
        m_resultsContainer->removeAllChildren();
        auto loadingLbl = CCLabelBMFont::create("Searching...", "bigFont.fnt");
        loadingLbl->setScale(0.5f);
        m_resultsContainer->addChild(loadingLbl);

        auto req = web::WebRequest();
        req.userAgent("");
        req.header("Content-Type", "application/x-www-form-urlencoded");

        std::string url;
        if (query.empty()) {
            req.bodyString("type=top&count=10&secret=Wmfd2893gb7");
            url = std::string("https://boomlings.com") + "/database/getGJScores20.php";
        } else {
            req.bodyString(fmt::format("str={}&page=0&secret=Wmfd2893gb7", query));
            url = std::string("https://boomlings.com") + "/database/getGJUsers20.php";
        }

        m_webListener.spawn(req.post(url), [this, query](web::WebResponse res) {
            m_resultsContainer->removeAllChildren();
            std::string body = res.string().unwrapOr("-1");

            if (!res.ok() || body == "-1" || body.empty()) {
                if (!query.empty()) {
                    FLAlertLayer::create("Error 1", "Oops! Such a player does not exist!", "OK")->show();
                }
                auto emptyLbl = CCLabelBMFont::create("No players found", "bigFont.fnt");
                emptyLbl->setScale(0.5f);
                m_resultsContainer->addChild(emptyLbl);
                return;
            }

            std::vector<std::string> foundNames;
            std::stringstream ss(body);
            std::string item;
            while (std::getline(ss, item, '|') && foundNames.size() < 8) {
                std::stringstream itemStream(item);
                std::string k, v;
                while (std::getline(itemStream, k, ':') && std::getline(itemStream, v, ':')) {
                    if (k == "1" && !v.empty()) {
                        foundNames.push_back(v);
                        break;
                    }
                }
            }

            if (foundNames.empty()) {
                FLAlertLayer::create("Error 1", "Oops! Such a player does not exist!", "OK")->show();
                return;
            }

            for (size_t i = 0; i < foundNames.size(); i++) {
                float y = 65.f - (i * 20.f);
                std::string pName = foundNames[i];

                auto rowMenu = CCMenu::create();
                rowMenu->setPosition({0.f, y});
                m_resultsContainer->addChild(rowMenu);

                auto nameLbl = CCLabelBMFont::create(pName.c_str(), "goldFont.fnt");
                nameLbl->setScale(0.6f);
                nameLbl->setAnchorPoint({0.f, 0.5f});
                nameLbl->setPosition({-145.f, 0.f});
                rowMenu->addChild(nameLbl);

                auto addSpr = ButtonSprite::create("+ Add", "bigFont.fnt", "GJ_button_01.png", 0.45f);
                auto addBtn = CCMenuItemSpriteExtra::create(addSpr, this, menu_selector(PlayerSearchPopup::onPickUser));
                addBtn->setUserObject("username", CCString::create(pName));
                addBtn->setPosition({115.f, 0.f});
                rowMenu->addChild(addBtn);
            }
        });
    }

    void onPickUser(CCObject* sender) {
        auto node = static_cast<CCNode*>(sender);
        if (auto strObj = static_cast<CCString*>(node->getUserObject("username"))) {
            if (m_onSelectPlayer) {
                m_onSelectPlayer(strObj->getCString());
            }
            this->onClose(nullptr);
        }
    }

public:
    static PlayerSearchPopup* create(std::function<void(std::string const&)> onSelect) {
        auto ret = new PlayerSearchPopup();
        if (ret && ret->init(std::move(onSelect))) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};
class CollabPopup : public geode::Popup {
protected:
    std::string m_levelKey;
    std::vector<CollabMember> m_members;
    CCNode* m_listContainer = nullptr;

    std::string getCurrentAccountName() {
        auto am = GJAccountManager::sharedState();
        if (am && !am->m_username.empty()) return am->m_username;
        auto gm = GameManager::sharedState();
        if (gm && !gm->m_playerName.empty()) return gm->m_playerName;
        return "Player";
    }

    bool init(std::string const& levelKey) {
        if (!Popup::init(440.f, 275.f)) return false;

        m_levelKey = levelKey;
        this->setTitle("Level Collab - Team & Roles");

        auto searchIcon = CCSprite::createWithSpriteFrameName("gj_findBtn_001.png");
        if (!searchIcon) searchIcon = CCSprite::createWithSpriteFrameName("GJ_zoomInBtn_001.png");
        searchIcon->setScale(0.75f);
        auto searchMenuBtn = CCMenuItemSpriteExtra::create(
            searchIcon, this, menu_selector(CollabPopup::onOpenPlayerBrowser)
        );
        searchMenuBtn->setPosition({412.f, 248.f});
        m_buttonMenu->addChild(searchMenuBtn);

        loadMembers();

        m_listContainer = CCNode::create();
        m_listContainer->setPosition({220.f, 132.f});
        m_mainLayer->addChild(m_listContainer);

        auto addBtnSpr = ButtonSprite::create("+ Add Manual (Max 10)", "goldFont.fnt", "GJ_button_01.png", 0.65f);
        auto addBtn = CCMenuItemSpriteExtra::create(addBtnSpr, this, menu_selector(CollabPopup::onAddMember));
        addBtn->setPosition({220.f, 24.f});
        m_buttonMenu->addChild(addBtn);

        refreshList();
        return true;
    }

    void onOpenPlayerBrowser(CCObject*) {
        if (m_members.size() >= 10) {
            FLAlertLayer::create("Limit Reached", "Maximum 10 members in a collab!", "OK")->show();
            return;
        }
        PlayerSearchPopup::create([this](std::string const& pickedName) {
            if (m_members.size() < 10) {
                m_members.push_back({pickedName, false, true, false, false});
                saveMembers();
                refreshList();
            }
        })->show();
    }

    void loadMembers() {
        m_members.clear();
        int count = Mod::get()->getSavedValue<int>(m_levelKey + "_count", 0);
        if (count == 0) {
            m_members.push_back({getCurrentAccountName(), true, true, true, true});
            saveMembers();
            return;
        }
        for (int i = 0; i < count && i < 10; i++) {
            std::string p = fmt::format("{}_m{}_", m_levelKey, i);
            CollabMember m;
            m.name = Mod::get()->getSavedValue<std::string>(p + "name", "Player");
            m.isOwner = Mod::get()->getSavedValue<bool>(p + "owner", false);
            m.isCreator = Mod::get()->getSavedValue<bool>(p + "creator", false);
            m.isDecoration = Mod::get()->getSavedValue<bool>(p + "deco", false);
            m.isTester = Mod::get()->getSavedValue<bool>(p + "tester", false);
            m_members.push_back(m);
        }
    }

    void saveMembers() {
        Mod::get()->setSavedValue(m_levelKey + "_count", static_cast<int>(m_members.size()));
        for (size_t i = 0; i < m_members.size(); i++) {
            std::string p = fmt::format("{}_m{}_", m_levelKey, i);
            Mod::get()->setSavedValue(p + "name", m_members[i].name);
            Mod::get()->setSavedValue(p + "owner", m_members[i].isOwner);
            Mod::get()->setSavedValue(p + "creator", m_members[i].isCreator);
            Mod::get()->setSavedValue(p + "deco", m_members[i].isDecoration);
            Mod::get()->setSavedValue(p + "tester", m_members[i].isTester);
        }
        (void)Mod::get()->saveData();
    }

    void refreshList() {
        m_listContainer->removeAllChildren();
        for (size_t i = 0; i < m_members.size(); i++) {
            float y = 86.f - (i * 18.f);
            auto& m = m_members[i];

            auto rowMenu = CCMenu::create();
            rowMenu->setPosition({0.f, y});
            m_listContainer->addChild(rowMenu);

            auto nameInput = TextInput::create(125.f, "Nickname");
            nameInput->setString(m.name);
            nameInput->setScale(0.65f);
            nameInput->setPosition({-145.f, 0.f});
            nameInput->setCallback([this, i](std::string const& text) {
                if (i < m_members.size()) {
                    m_members[i].name = text;
                    saveMembers();
                }
            });
            rowMenu->addChild(nameInput);

            auto addRoleBtn = [&](const char* label, bool active, float xPos, int roleType) {
                auto spr = ButtonSprite::create(
                    label, "bigFont.fnt",
                    active ? "GJ_button_01.png" : "GJ_button_04.png", 0.44f
                );
                auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(CollabPopup::onToggleRole));
                btn->setTag(static_cast<int>(i * 10 + roleType));
                btn->setPosition({xPos, 0.f});
                rowMenu->addChild(btn);
            };

            addRoleBtn("Owner", m.isOwner, -42.f, 1);
            addRoleBtn("Creator", m.isCreator, 18.f, 2);
            addRoleBtn("Deco", m.isDecoration, 78.f, 3);
            addRoleBtn("Tester", m.isTester, 132.f, 4);

            auto delSpr = ButtonSprite::create("X", "bigFont.fnt", "GJ_button_06.png", 0.44f);
            auto delBtn = CCMenuItemSpriteExtra::create(delSpr, this, menu_selector(CollabPopup::onRemoveMember));
            delBtn->setTag(static_cast<int>(i));
            delBtn->setPosition({180.f, 0.f});
            rowMenu->addChild(delBtn);
        }
    }

    void onToggleRole(CCObject* sender) {
        int tag = sender->getTag();
        size_t idx = tag / 10;
        int role = tag % 10;
        if (idx >= m_members.size()) return;

        if (role == 1) m_members[idx].isOwner = !m_members[idx].isOwner;
        if (role == 2) m_members[idx].isCreator = !m_members[idx].isCreator;
        if (role == 3) m_members[idx].isDecoration = !m_members[idx].isDecoration;
        if (role == 4) m_members[idx].isTester = !m_members[idx].isTester;

        saveMembers();
        refreshList();
    }

    void onAddMember(CCObject*) {
        if (m_members.size() >= 10) {
            FLAlertLayer::create("Limit Reached", "Maximum 10 members in a collab!", "OK")->show();
            return;
        }
        m_members.push_back({"", false, true, false, false});
        saveMembers();
        refreshList();
    }

    void onRemoveMember(CCObject* sender) {
        size_t idx = sender->getTag();
        if (idx < m_members.size()) {
            m_members.erase(m_members.begin() + idx);
            saveMembers();
            refreshList();
        }
    }

public:
    static CollabPopup* create(std::string const& levelKey) {
        auto ret = new CollabPopup();
        if (ret && ret->init(levelKey)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(CollabEditLevelLayer, EditLevelLayer) {
    bool init(GJGameLevel* level) {
        if (!EditLevelLayer::init(level)) return false;

        auto menu = this->getChildByID("folder-menu");
        if (!menu) {
            menu = CCMenu::create();
            menu->setPosition({35.f, 120.f});
            this->addChild(menu);
        }

        auto btnSpr = ButtonSprite::create("Collab", "goldFont.fnt", "GJ_button_01.png", 0.7f);
        auto btn = CCMenuItemSpriteExtra::create(btnSpr, this, menu_selector(CollabEditLevelLayer::onOpenCollab));
        menu->addChild(btn);
        menu->updateLayout();

        return true;
    }

    void onOpenCollab(CCObject*) {
        int lvlId = m_level->m_levelID.value();
        std::string key = (lvlId > 0)
            ? fmt::format("collab_online_{}", lvlId)
            : fmt::format("collab_local_idx_{}", m_level->m_levelIndex);

        CollabPopup::create(key)->show();
    }
};
