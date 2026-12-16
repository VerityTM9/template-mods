#include <Geode/Geode.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;

struct CollabMember {
    std::string name = "";
    bool isOwner = false;
    bool isCreator = false;
    bool isDecoration = false;
    bool isTester = false;
    bool isVerified = false;
};

class CollabPopup : public geode::Popup {
protected:
    std::string m_levelKey;
    std::vector<CollabMember> m_members;
    CCNode* m_listContainer = nullptr;
    EventListener<web::WebTask> m_webListener;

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

        loadMembers();

        m_listContainer = CCNode::create();
        m_listContainer->setPosition({220.f, 132.f});
        m_mainLayer->addChild(m_listContainer);

        auto addBtnSpr = ButtonSprite::create("+ Add Member (Max 10)", "goldFont.fnt", "GJ_button_01.png", 0.7f);
        auto addBtn = CCMenuItemSpriteExtra::create(addBtnSpr, this, menu_selector(CollabPopup::onAddMember));
        addBtn->setPosition({220.f, 24.f});
        m_buttonMenu->addChild(addBtn);

        refreshList();
        return true;
    }

    void loadMembers() {
        m_members.clear();
        int count = Mod::get()->getSavedValue<int>(m_levelKey + "_count", 0);
        if (count == 0) {
            m_members.push_back({getCurrentAccountName(), true, true, true, true, true});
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
            m.isVerified = Mod::get()->getSavedValue<bool>(p + "verified", false);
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
            Mod::get()->setSavedValue(p + "verified", m_members[i].isVerified);
        }
        Mod::get()->saveData();
    }

    void refreshList() {
        m_listContainer->removeAllChildren();
        for (size_t i = 0; i < m_members.size(); i++) {
            float y = 86.f - (i * 18.f);
            auto& m = m_members[i];

            auto rowMenu = CCMenu::create();
            rowMenu->setPosition({0.f, y});
            m_listContainer->addChild(rowMenu);

            auto nameInput = TextInput::create(115.f, "Nickname");
            nameInput->setString(m.name);
            nameInput->setScale(0.62f);
            nameInput->setPosition({-155.f, 0.f});
            nameInput->setCallback([this, i](std::string const& text) {
                if (i < m_members.size()) {
                    m_members[i].name = text;
                    m_members[i].isVerified = false;
                    saveMembers();
                }
            });
            rowMenu->addChild(nameInput);

            auto checkSpr = ButtonSprite::create(
                m.isVerified ? "OK" : "?", "bigFont.fnt",
                m.isVerified ? "GJ_button_01.png" : "GJ_button_05.png", 0.42f
            );
            auto checkBtn = CCMenuItemSpriteExtra::create(checkSpr, this, menu_selector(CollabPopup::onVerifyPlayer));
            checkBtn->setTag(static_cast<int>(i));
            checkBtn->setPosition({-98.f, 0.f});
            rowMenu->addChild(checkBtn);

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

    void onVerifyPlayer(CCObject* sender) {
        size_t idx = sender->getTag();
        if (idx >= m_members.size()) return;

        std::string targetName = m_members[idx].name;
        if (targetName.empty()) {
            FLAlertLayer::create("Error 1", "Oops! Such a player does not exist!", "OK")->show();
            return;
        }

        auto req = web::WebRequest();
        req.userAgent("");
        req.bodyString(fmt::format("str={}&secret=Wmfd2893gb7", targetName));

        m_webListener.bind([this, idx, targetName](web::WebTask::Event* e) {
            if (web::WebResponse* res = e->getValue()) {
                std::string body = res->string().unwrapOr("-1");
                if (!res->ok() || body == "-1" || body.empty()) {
                    if (idx < m_members.size()) {
                        m_members[idx].isVerified = false;
                        saveMembers();
                        refreshList();
                    }
                    FLAlertLayer::create("Error 1", "Oops! Such a player does not exist!", "OK")->show();
                } else {
                    if (idx < m_members.size()) {
                        m_members[idx].isVerified = true;
                        saveMembers();
                        refreshList();
                    }
                    FLAlertLayer::create("Verified", fmt::format("Player <cg>{}</c> found!", targetName), "OK")->show();
                }
            }
        });

        m_webListener.setFilter(req.post("https://boomlings.com"));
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
        m_members.push_back({"", false, true, false, false, false});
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
