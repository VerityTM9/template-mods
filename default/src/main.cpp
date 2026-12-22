#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <cctype>

using namespace geode::prelude;

std::string censorMessage(const std::string& input) {
    static const std::vector<std::string> bannedWords = {
        "fuck", "shit", "bitch", "asshole", "bastard", "dick", "idiot",
        "бля", "блять", "сука", "нахуй", "хуй", "пизда", "ебать", "дебил", "лох"
    };

    std::stringstream ss(input);
    std::string word;
    std::string result;
    bool first = true;

    while (ss >> word) {
        if (!first) result += " ";
        first = false;

        std::string lowerWord = word;
        std::transform(lowerWord.begin(), lowerWord.end(), lowerWord.begin(),
                       [](unsigned char c) { return std::tolower(c); });

        bool isBanned = false;
        for (const auto& bad : bannedWords) {
            if (lowerWord.find(bad) != std::string::npos) {
                isBanned = true;
                break;
            }
        }

        if (isBanned) {
            size_t charCount = 0;
            for (unsigned char c : word) {
                if ((c & 0xC0) != 0x80) charCount++;
            }
            result += std::string(charCount > 0 ? charCount : 3, '#');
        } else {
            result += word;
        }
    }
    return result;
}
class RobloxPlaceLayer : public CCLayer {
protected:
    bool m_chatOpen = false;
    int m_selectedSlot = -1;
    CCMenuItemSpriteExtra* m_chatBtn = nullptr;
    CCNode* m_chatPanel = nullptr;
    CCLabelBMFont* m_chatLogLabel = nullptr;
    std::vector<CCMenuItemSpriteExtra*> m_slotButtons;
    std::vector<std::string> m_chatMessages;

    bool init(std::string placeName, std::string roomOwner) {
        if (!CCLayer::init()) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto bg = CCLayerColor::create({22, 26, 38, 255});
        this->addChild(bg, -2);

        auto title = CCLabelBMFont::create(
            fmt::format("{} | [owner] {}", placeName, roomOwner).c_str(),
            "bigFont.fnt"
        );
        title->setScale(0.45f);
        title->setColor({100, 220, 255});
        title->setPosition({winSize.width / 2.f, winSize.height - 20.f});
        this->addChild(title);

        auto topMenu = CCMenu::create();
        topMenu->setPosition({0, 0});
        this->addChild(topMenu, 10);

        auto escSpr = CCSprite::create("menu_esc_btn.png"_spr);
        escSpr->setScale(0.28f);
        auto escBtn = CCMenuItemSpriteExtra::create(escSpr, this, menu_selector(RobloxPlaceLayer::onExitPlace));
        escBtn->setPosition({28.f, winSize.height - 25.f});
        topMenu->addChild(escBtn);

        auto chatSpr = CCSprite::create("chat_closed.png"_spr);
        chatSpr->setScale(0.28f);
        m_chatBtn = CCMenuItemSpriteExtra::create(chatSpr, this, menu_selector(RobloxPlaceLayer::onToggleChat));
        m_chatBtn->setPosition({68.f, winSize.height - 25.f});
        topMenu->addChild(m_chatBtn);

        auto bagSpr = CCSprite::create("backpack_btn.png"_spr);
        bagSpr->setScale(0.28f);
        auto bagBtn = CCMenuItemSpriteExtra::create(bagSpr, this, menu_selector(RobloxPlaceLayer::onOpenBackpack));
        bagBtn->setPosition({108.f, winSize.height - 25.f});
        topMenu->addChild(bagBtn);

        m_chatPanel = CCNode::create();
        m_chatPanel->setVisible(false);
        this->addChild(m_chatPanel, 9);

        auto chatBg = CCLayerColor::create({0, 0, 0, 165}, 240.f, 120.f);
        chatBg->setPosition({15.f, winSize.height - 165.f});
        m_chatPanel->addChild(chatBg);

        m_chatMessages = {
            "[OWNER] VerityTM9: Welcome to Roblox Dash!",
            fmt::format("[owner] {}: Stand ready for Gobux & Dashbux!", roomOwner),
            "Player123: This is " + censorMessage("fuck") + " awesome!"
        };

        std::string fullChat;
        for (const auto& msg : m_chatMessages) fullChat += msg + "\n";

        m_chatLogLabel = CCLabelBMFont::create(fullChat.c_str(), "chatFont.fnt");
        m_chatLogLabel->setScale(0.55f);
        m_chatLogLabel->setAnchorPoint({0.f, 1.f});
        m_chatLogLabel->setPosition({22.f, winSize.height - 52.f});
        m_chatPanel->addChild(m_chatLogLabel);
        auto hotbarMenu = CCMenu::create();
        hotbarMenu->setPosition({0, 0});
        this->addChild(hotbarMenu, 10);

#ifdef GEODE_IS_MOBILE
        int slotCount = 3;
#else
        int slotCount = 10;
#endif
        float spacing = 44.f;
        float startX = (winSize.width - (slotCount - 1) * spacing) / 2.f;

        for (int i = 0; i < slotCount; i++) {
            auto slotSpr = CCSprite::create("slot_empty.png"_spr);
            slotSpr->setScale(0.32f);

            auto btn = CCMenuItemSpriteExtra::create(slotSpr, this, menu_selector(RobloxPlaceLayer::onSlotClick));
            btn->setTag(i);
            btn->setPosition({startX + i * spacing, 28.f});

            int keyNum = (i == 9) ? 0 : (i + 1);
            auto numLbl = CCLabelBMFont::create(std::to_string(keyNum).c_str(), "bigFont.fnt");
            numLbl->setScale(0.3f);
            numLbl->setPosition({10.f, 10.f});
            btn->addChild(numLbl);

            hotbarMenu->addChild(btn);
            m_slotButtons.push_back(btn);
        }

        auto standSpr = CCSprite::create("please_donate_icon.png"_spr);
        standSpr->setScale(0.45f);
        standSpr->setPosition({winSize.width / 2.f, winSize.height / 2.f});
        this->addChild(standSpr);

        return true;
    }

    void onToggleChat(CCObject*) {
        m_chatOpen = !m_chatOpen;
        m_chatPanel->setVisible(m_chatOpen);

        auto newSpr = CCSprite::create(m_chatOpen ? "chat_open.png"_spr : "chat_closed.png"_spr);
        newSpr->setScale(0.28f);
        m_chatBtn->setNormalImage(newSpr);
    }

    void onOpenBackpack(CCObject*) {
        FLAlertLayer::create(
            "Backpack",
            "Here are your extra tools and items.\nTap any hotbar slot below to equip!",
            "OK"
        )->show();
    }

    void onSlotClick(CCObject* sender) {
        int clicked = sender->getTag();
        m_selectedSlot = (m_selectedSlot == clicked) ? -1 : clicked;

        for (int i = 0; i < (int)m_slotButtons.size(); i++) {
            bool isActive = (i == m_selectedSlot);
            auto spr = CCSprite::create(isActive ? "slot_active.png"_spr : "slot_empty.png"_spr);
            spr->setScale(0.32f);
            m_slotButtons[i]->setNormalImage(spr);
        }
    }

    void onExitPlace(CCObject*) {
        CCDirector::sharedDirector()->popSceneWithTransition(0.3f, PopTransition::kPopTransitionFade);
    }

public:
    static CCScene* scene(std::string placeName, std::string roomOwner) {
        auto scene = CCScene::create();
        auto layer = new RobloxPlaceLayer();
        if (layer && layer->init(placeName, roomOwner)) {
            layer->autorelease();
            scene->addChild(layer);
            return scene;
        }
        CC_SAFE_DELETE(layer);
        return nullptr;
    }
};

class RobloxDashPopup : public geode::Popup {
protected:
    bool init() {
        if (!Popup::init(420.f, 260.f)) return false;

        this->setTitle("ROBLOX DASH");
        auto winSize = m_mainLayer->getContentSize();

        std::string username = GJAccountManager::sharedState()->m_username;
        if (username.empty()) username = "Player";

        bool isCreator = (username == "VerityTM9");
        std::string badgeText = isCreator
            ? fmt::format("[OWNER] {}", username)
            : fmt::format("Player: {}", username);

        auto userLabel = CCLabelBMFont::create(badgeText.c_str(), "goldFont.fnt");
        userLabel->setScale(0.6f);
        userLabel->setAnchorPoint({0.f, 0.5f});
        userLabel->setPosition({22.f, winSize.height - 48.f});
        m_mainLayer->addChild(userLabel);

        int gobux = Mod::get()->getSavedValue<int64_t>("gobux", 25);
        auto gobuxIcon = CCSprite::create("Gobux.png"_spr);
        gobuxIcon->setScale(0.22f);
        gobuxIcon->setPosition({winSize.width - 135.f, winSize.height - 48.f});
        m_mainLayer->addChild(gobuxIcon);

        auto gobuxLbl = CCLabelBMFont::create(std::to_string(gobux).c_str(), "bigFont.fnt");
        gobuxLbl->setScale(0.45f);
        gobuxLbl->setAnchorPoint({0.f, 0.5f});
        gobuxLbl->setPosition({winSize.width - 120.f, winSize.height - 48.f});
        m_mainLayer->addChild(gobuxLbl);

        int dashbux = Mod::get()->getSavedValue<int64_t>("dashbux", 150);
        auto dashbuxIcon = CCSprite::create("Dashbux.png"_spr);
        dashbuxIcon->setScale(0.22f);
        dashbuxIcon->setPosition({winSize.width - 70.f, winSize.height - 48.f});
        m_mainLayer->addChild(dashbuxIcon);

        auto dashbuxLbl = CCLabelBMFont::create(std::to_string(dashbux).c_str(), "bigFont.fnt");
        dashbuxLbl->setScale(0.45f);
        dashbuxLbl->setAnchorPoint({0.f, 0.5f});
        dashbuxLbl->setPosition({winSize.width - 55.f, winSize.height - 48.f});
        m_mainLayer->addChild(dashbuxLbl);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_mainLayer->addChild(menu);

        auto pdIcon = CCSprite::create("please_donate_icon.png"_spr);
        pdIcon->setScale(0.42f);
        auto pdBtn = CCMenuItemSpriteExtra::create(pdIcon, this, menu_selector(RobloxDashPopup::onJoinPleaseDonate));
        pdBtn->setPosition({winSize.width / 2.f, winSize.height / 2.f - 5.f});
        menu->addChild(pdBtn);

        auto pdTitle = CCLabelBMFont::create("PLS DONATE! (Gobux & Dashbux)", "bigFont.fnt");
        pdTitle->setScale(0.42f);
        pdTitle->setPosition({winSize.width / 2.f, 32.f});
        m_mainLayer->addChild(pdTitle);

        return true;
    }

    void onJoinPleaseDonate(CCObject*) {
        this->onClose(nullptr);
        auto scene = RobloxPlaceLayer::scene("PLS DONATE!", "VerityTM9");
        CCDirector::sharedDirector()->pushScene(CCTransitionFade::create(0.3f, scene));
    }

public:
    static RobloxDashPopup* create() {
        auto ret = new RobloxDashPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(RobloxMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto bottomMenu = this->getChildByID("bottom-menu");
        if (bottomMenu) {
            auto btnSpr = CCSprite::create("Goblox_button.png"_spr);
            btnSpr->setScale(0.35f);

            auto myBtn = CCMenuItemSpriteExtra::create(
                btnSpr, this, menu_selector(RobloxMenuLayer::onOpenRobloxDash)
            );
            myBtn->setID("roblox-dash-btn"_spr);
            bottomMenu->addChild(myBtn);
            bottomMenu->updateLayout();
        }
        return true;
    }

    void onOpenRobloxDash(CCObject*) {
        bool accepted = Mod::get()->getSavedValue<bool>("accepted-tos", false);
        if (!accepted) {
            geode::createQuickPopup(
                "Privacy Policy & Terms",
                "Welcome to Roblox Dash!\n"
                "1. No swearing or spam in chat (filtered with ###).\n"
                "2. No multiplayer cheats.\n"
                "3. Your GD username and Account ID are used for Gobux/Dashbux balance.\n\n"
                "Do you accept these terms?",
                "Decline", "Accept",
                [](auto, bool btn2) {
                    if (btn2) {
                        Mod::get()->setSavedValue<bool>("accepted-tos", true);
                        RobloxDashPopup::create()->show();
                    }
                }
            );
        } else {
            RobloxDashPopup::create()->show();
        }
    }
};
