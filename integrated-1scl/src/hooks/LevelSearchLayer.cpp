#include "../classes/SCLListLayer.hpp"
#include <Geode/cocos/layers_scenes_transitions_nodes/CCTransition.h>
#include <Geode/modify/LevelSearchLayer.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>

using namespace geode::prelude;

class $modify(SCLLevelSearchLayer, LevelSearchLayer) {
    bool init(int searchType) {
        if (!LevelSearchLayer::init(searchType)) return false;

        auto sclButtonSprite = CircleButtonSprite::createWithSprite("sclBtn.png"_spr);
        sclButtonSprite->getTopNode()->setScale(1.0f);
        sclButtonSprite->setScale(0.8f);
        auto sclButton = CCMenuItemSpriteExtra::create(sclButtonSprite, this, menu_selector(SCLLevelSearchLayer::onSCLLevels));
        sclButton->setID("scl-button"_spr);
        if (auto menu = getChildByID("other-filter-menu")) {
            menu->addChild(sclButton);
            menu->updateLayout();
        }

        return true;
    }

    void onSCLLevels(CCObject* sender) {
        CCDirector::get()->pushScene(CCTransitionFade::create(0.5f, SCLListLayer::scene()));
    }
};
