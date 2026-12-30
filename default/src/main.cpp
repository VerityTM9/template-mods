#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

class DecoForgePopup : public Popup {
protected:
    CCLabelBMFont* m_categoryLabel = nullptr;
    CCLabelBMFont* m_selectionLabel = nullptr;
    CCMenu* m_objectsMenu = nullptr;

    bool init() {
        if (!Popup::init(380.f, 280.f)) {
            return false;
        }

        this->setTitle("DecoForge");

        auto size = this->getContentSize();

        // Заголовок
        auto title = CCLabelBMFont::create(
            "SELECT DECORATION",
            "goldFont.fnt"
        );

        title->setScale(0.65f);
        title->setPosition({
            size.width / 2,
            size.height - 35.f
        });

        this->addChild(title);

        // Категории
        const char* categories[] = {
            "BG",
            "G",
            "BLOCKS",
            "SPIKES",
            "DETAILS",
            "OTHER"
        };

        auto categoryMenu = CCMenu::create();

        for (int i = 0; i < 6; i++) {
            auto sprite = ButtonSprite::create(
                categories[i],
                45,
                true,
                "goldFont.fnt",
                "GJ_button_01.png",
                25.f,
                0.65f
            );

            auto button = CCMenuItemSpriteExtra::create(
                sprite,
                this,
                menu_selector(DecoForgePopup::onCategory)
            );

            button->setTag(i);

            button->setPosition({
                -150.f + i * 60.f,
                0.f
            });

            categoryMenu->addChild(button);
        }

        categoryMenu->setPosition({
            size.width / 2,
            size.height - 75.f
        });

        this->addChild(categoryMenu);

        // Название категории
        m_categoryLabel = CCLabelBMFont::create(
            "Choose a category",
            "bigFont.fnt"
        );

        m_categoryLabel->setScale(0.55f);
        m_categoryLabel->setPosition({
            size.width / 2,
            size.height - 110.f
        });

        this->addChild(m_categoryLabel);

        // Область блоков
        m_objectsMenu = CCMenu::create();

        m_objectsMenu->setPosition({
            size.width / 2,
            size.height / 2 - 5.f
        });

        this->addChild(m_objectsMenu);

        // Информация о выборе
        m_selectionLabel = CCLabelBMFont::create(
            "No decoration selected",
            "bigFont.fnt"
        );

        m_selectionLabel->setScale(0.45f);
        m_selectionLabel->setPosition({
            size.width / 2,
            48.f
        });

        this->addChild(m_selectionLabel);

        return true;
    }

    void onCategory(CCObject* sender) {
        auto button = static_cast<CCNode*>(sender);
        int category = button->getTag();

        const char* names[] = {
            "Background",
            "Ground",
            "Blocks",
            "Spikes",
            "Details",
            "Other"
        };

        m_categoryLabel->setString(names[category]);

        // Очищаем старые элементы
        m_objectsMenu->removeAllChildren();

        if (category == 2) {
            showBlocks();
        }
    }

    void showBlocks() {
        // Временные кнопки выбора.
        // Здесь позже подключим настоящие игровые объекты.

        for (int i = 0; i < 12; i++) {
            auto sprite = ButtonSprite::create(
                fmt::format("BLOCK {}", i + 1).c_str(),
                40,
                true,
                "goldFont.fnt",
                "GJ_button_01.png",
                25.f,
                0.6f
            );

            auto button = CCMenuItemSpriteExtra::create(
                sprite,
                this,
                menu_selector(DecoForgePopup::onBlockSelected)
            );

            button->setTag(i + 1);

            button->setPosition({
                -120.f + (i % 4) * 80.f,
                35.f - (i / 4) * 45.f
            });

            m_objectsMenu->addChild(button);
        }
    }

    void onBlockSelected(CCObject* sender) {
        auto button = static_cast<CCNode*>(sender);

        int blockID = button->getTag();

        m_selectionLabel->setString(
            fmt::format(
                "Selected block: {}",
                blockID
            ).c_str()
        );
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

// =================================
// EDITOR BUTTON
// =================================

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
