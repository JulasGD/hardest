#include <Geode/Geode.hpp>
#include <Geode/modify/ProfilePage.hpp>

using namespace geode::prelude;

class $modify(MyProfilePage, ProfilePage) {
    void loadPageFromUserInfo(GJUserScore* score) {
        ProfilePage::loadPageFromUserInfo(score);

        auto menu = this->getChildByIDRecursive("left-menu");
        if (!menu) return;

        if (menu->getChildByID("hardest-button"_spr)) return;

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_demonIcon_001.png");
        if (!sprite) return;
        sprite->setScale(1.1f);

        auto btn = CCMenuItemExt::createSpriteExtra(
            sprite,
            [score](CCMenuItemSpriteExtra* sender) {
                std::string playerName = score->m_userName;
                std::string hardestLevel = "Acropolis (Insane Demon)";

                FLAlertLayer::create(
                    "Hardest Gracza",
                    fmt::format("Najtrudniejszy poziom gracza <cg>{}</c> to:\n<cy>{}</c>", playerName, hardestLevel),
                    "OK"
                )->show();
            }
        );

        btn->setID("hardest-button"_spr);
        menu->addChild(btn);
        menu->updateLayout();
    }
};
