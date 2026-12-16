#include <Geode/Geode.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

using namespace geode::prelude;

struct CollabMember {
    std::string name = "";
    bool isOwner = false;
    bool isCreator = false;
    bool isDecoration = false;
    bool isTester = false;
};

class CollabPopup : public geode::Popup {
protected:
    std::string m_levelKey;
    std::vector<CollabMember> m_members;
    CCNode* m_listContainer = nullptr;

    bool init(std::string const& levelKey) {
        if (!Popup::init(420.f, 270.f)) return false;

        m_levelKey = levelKey;
        this->setTitle("Level Collab - Team & Roles");

        loadMembers();

        m_listContainer = CCNode::create();
        m_listContainer->setPosition({210.f, 130.f});
        m_mainLayer->addChild(m_listContainer);

        auto addBtnSpr = ButtonSprite::create("+ Add Member (Max 10)", "goldFont.fnt", "GJ_button_01.png", 0.7f);
        auto addBtn = CCMenuItemSpriteExtra::create(
            addBtnSpr, this, menu_selector(CollabPopup::onAddMember)
        );
        addBtn->setPosition({210.f, 25.f});
        m_buttonMenu->addChild(addBtn);

        refreshList();
        return true;
    }

    void loadMembers() {
        m_members.clear();
        int count = Mod::get()->getSavedValue<int>(m_levelKey + "_count", 0);
        if (count == 0) {
            m_members.push_back({"VerityTM9", true, true, true, true});
            saveMembers();
            return;
        }
        for (int i = 0; i < count && i < 10; i++) {
            std::string prefix = fmt::format("{}_m{}_", m_levelKey, i);
            CollabMember m;
            m.name = Mod::get()->getSavedValue<std::string>(prefix + "name", "Player");
            m.isOwner = Mod::get()->getSavedValue<bool>(prefix + "owner", false);
            m.isCreator = Mod::get()->getSavedValue<bool>(prefix + "creator", false);
            m.isDecoration = Mod::get()->getSavedValue<bool>(prefix + "deco", false);
            m.isTester = Mod::get()->getSavedValue<bool>(prefix + "tester", false);
            m_members.push_back(m);
        }
    }

    void saveMembers() {
        Mod::get()->setSavedValue(m_levelKey + "_count", static_cast<int>(m_members.size()));
        for (size_t i = 0; i < m_members.size(); i++) {
            std::string prefix = fmt::format("{}_m{}_", m_levelKey, i);
            Mod::get()->setSavedValue(prefix + "name", m_members[i].name);
            Mod::get()->setSavedValue(prefix + "owner", m_members[i].isOwner);
            Mod::get()->setSavedValue(prefix + "creator", m_members[i].isCreator);
            Mod::get()->setSavedValue(prefix + "deco", m_members[i].isDecoration);
            Mod::get()->setSavedValue(prefix + "tester", m_members[i].isTester);
        }
    }

    void refreshList() {
        m_listContainer->removeAllChildren();

        float startY = 85.f;
        float stepY = 18.f;

        for (size_t i = 0; i < m_members.size(); i++) {
            float y = startY - (i * stepY);
            auto& m = m_members[i];

            auto rowMenu = CCMenu::create();
            rowMenu->setPosition({0.f, y});
            m_listContainer->addChild(rowMenu);

            auto nameInput = TextInput::create(115.f, "Nickname");
            nameInput->setString(m.name);
            nameInput->setScale(0.65f);
            nameInput->setPosition({-135.f, 0.f});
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
                    active ? "GJ_button_01.png" : "GJ_button_04.png", 0.45f
                );
                auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(CollabPopup::onToggleRole));
                btn->setTag(static_cast<int>(i * 10 + roleType));
                btn->setPosition({xPos, 0.f});
                rowMenu->addChild(btn);
            };

            addRoleBtn("Owner", m.isOwner, -45.f, 1);
            addRoleBtn("Creator", m.isCreator, 15.f, 2);
            addRoleBtn("Deco", m.isDecoration, 75.f, 3);
            addRoleBtn("Tester", m.isTester, 130.f, 4);

            auto delSpr = ButtonSprite::create("X", "bigFont.fnt", "GJ_button_06.png", 0.45f);
            auto delBtn = CCMenuItemSpriteExtra::create(delSpr, this, menu_selector(CollabPopup::onRemoveMember));
            delBtn->setTag(static_cast<int>(i));
            delBtn->setPosition({175.f, 0.f});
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
        m_members.push_back({fmt::format("Player {}", m_members.size() + 1), false, true, false, false});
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
        std::string key = fmt::format("lvl_{}_{}", m_level->m_levelName, m_level->m_levelID.value());
        CollabPopup::create(key)->show();
    }
};
