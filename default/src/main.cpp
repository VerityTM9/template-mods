#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

// ================================
// DECOFORGE POPUP
// ================================

class DecoForgePopup : public Popup {
protected:
    CCLabelBMFont* m_categoryLabel = nullptr;

    bool init() {
        if (!Popup::init(380.f, 260.f)) {
            return false;
        }

        this->setTitle("DecoForge");

        auto size = this->getContentSize();

        auto title = CCLabelBMFont::create(
            "SELECT DECORATION",
            "goldFont.fnt"
        );

        title->setScale(0.65f);
        title->setPosition({
            size.width / 2,
            size.height - 55.f
        });

        this->addChild(title);

        const char* categories[] = {
            "BG",
            "G",
            "BLOCKS",
            "SPIKES",
            "DETAILS",
            "OTHER"
        };

        auto categoryMenu = CCMenu::create();

        float startX = size.width / 2 - 135.f;

        for (int i = 0; i < 6; i++) {
            auto sprite = ButtonSprite::create(
                categories[i],
                45,
                true,
                "goldFont.fnt",
                "GJ_button_01.png",
                25.f,
                0.7f
            );

            auto button = CCMenuItemSpriteExtra::create(
                sprite,
                this,
                menu_selector(DecoForgePopup::onCategory)
            );

            button->setTag(i);

            button->setPosition({
                startX + i * 54.f,
                0.f
            });

            categoryMenu->addChild(button);
        }

        categoryMenu->setPosition({
            0.f,
            75.f
        });

        this->addChild(categoryMenu);

        m_categoryLabel = CCLabelBMFont::create(
            "Choose a category",
            "bigFont.fnt"
        );

        m_categoryLabel->setScale(0.55f);
        m_categoryLabel->setPosition({
            size.width / 2,
            size.height / 2
        });

        this->addChild(m_categoryLabel);

        return true;
    }

    void onCategory(CCObject* sender) {
        auto button = static_cast<CCNode*>(sender);
        int category = button->getTag();

        const char* names[] = {
            "Background decorations",
            "Ground decorations",
            "Blocks",
            "Spikes",
            "Details",
            "Other decorations"
        };

        m_categoryLabel->setString(names[category]);
    }

public:
    static DecoForgePopup* create() {
        auto ret = new DecoForgePopup();

        if (ret->init()) {
            ret->autorelease();
            return ret;
        }

        delete ret;
        return nullptr;
    }
};

// ================================
// EDITOR BUTTON
// ================================

class $modify(DecoForgeEditor, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) {
            return false;
        }

        auto winSize =
            CCDirector::sharedDirector()->getWinSize();

        auto buttonSprite = ButtonSprite::create(
            "DECOR",
            40,
            true,
            "goldFont.fnt",
            "GJ_button_01.png",
            30.f,
            0.8f
        );

        auto button = CCMenuItemSpriteExtra::create(
            buttonSprite,
            this,
            menu_selector(DecoForgeEditor::onDecorButton)
        );

        button->setID("decoforge-button"_spr);

        auto menu = CCMenu::create();
        menu->addChild(button);

        menu->setPosition({
            winSize.width - 45.f,
            winSize.height - 45.f
        });

        menu->setID("decoforge-menu"_spr);

        this->addChild(menu, 100);

        return true;
    }

    void onDecorButton(CCObject*) {
        auto popup = DecoForgePopup::create();

        if (popup) {
            popup->show();
        }
    }
};
