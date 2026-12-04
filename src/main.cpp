#include <Geode/Geode.hpp>
#include <Geode/modify/ProfilePage.hpp>

using namespace geode::prelude;

class $modify(MyProfilePage, ProfilePage) {
    bool init(int accountID, bool ownProfile) {
        if (!ProfilePage::init(accountID, ownProfile)) return false;

        // Szukamy lewego menu w profilu
        auto menu = this->getChildByIDRecursive("left-menu");
        if (!menu) return true;

        // Tworzymy ikonę przycisku
        auto sprite = CCSprite::createWithSpriteFrameName("GJ_demonIcon_001.png");
        if (!sprite) return true;
        sprite->setScale(1.1f);

        auto btn = CCMenuItemExt::createSpriteExtra(
            sprite,
            [this](CCMenuItemSpriteExtra* sender) {
                std::string playerName = this->m_score ? this->m_score->m_userName : "Gracz";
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

        return true;
    }
};
