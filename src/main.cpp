#include <Geode/Geode.hpp>
#include <Geode/modify/ProfilePage.hpp>

using namespace geode::prelude;

class $modify(MyProfilePage, ProfilePage) {
    // Funkcja wywoływana podczas ładowania danych profilu
    void loadPageFromUserInfo(GJUserScore* score) {
        ProfilePage::loadPageFromUserInfo(score);

        // Szukamy lewego menu w profilu (wymaga modyfikacji Node IDs)
        auto menu = this->getChildByIDRecursive("left-menu");
        if (!menu) return;

        // Zapobiegamy duplikowaniu przycisku przy odświeżaniu profilu
        if (menu->getChildByID("hardest-button"_spr)) return;

        // Tworzymy ikonę przycisku (np. czerwona ikona demona z gry)
        auto sprite = CCSprite::createWithSpriteFrameName("GJ_demonIcon_001.png");
        sprite->setScale(1.1f);

        // Tworzymy przycisk z akcją po kliknięciu
        auto btn = CCMenuItemExt::createSpriteExtra(
            sprite,
            [score](CCMenuItemSpriteExtra* sender) {
                // Przykładowe dane - docelowo można je pobierać z własnego serwera/API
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
        menu->updateLayout(); // Automatycznie układa przyciski w menu
    }
};
