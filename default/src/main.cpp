#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

class $modify(DecoForgeEditor, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) {
            return false;
        }

        auto winSize = CCDirector::sharedDirector()->getWinSize();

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
        FLAlertLayer::create(
            "DecoForge",
            "Welcome to DecoForge!",
            "OK"
        )->show();
    }
};
