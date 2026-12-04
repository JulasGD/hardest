#include <Geode/Geode.hpp>
#include <Geode/modify/ProfilePage.hpp>

using namespace geode::prelude;

int getDifficultyWeight(GJGameLevel* level) {
    if (level->m_demon.value() != 0) {
        switch (level->m_demonDifficulty) {
            case 6: return 100; // Extreme Demon
            case 5: return 90;  // Insane Demon (np. Acropolis)
            case 0: return 80;  // Hard Demon
            case 4: return 70;  // Medium Demon
            case 3: return 60;  // Easy Demon
            default: return 80;
        }
    }
    return static_cast<int>(level->m_difficulty) * 10;
}

std::string getDifficultyName(GJGameLevel* level) {
    if (level->m_demon.value() != 0) {
        switch (level->m_demonDifficulty) {
            case 6: return "Extreme Demon";
            case 5: return "Insane Demon";
            case 0: return "Hard Demon";
            case 4: return "Medium Demon";
            case 3: return "Easy Demon";
            default: return "Demon";
        }
    }
    return "Zwykły poziom";
}

class $modify(AutoHardestProfile, ProfilePage) {
    void loadPageFromUserInfo(GJUserScore* score) {
        ProfilePage::loadPageFromUserInfo(score);

        // Przycisk pojawia się teraz w dolnym menu każdego profilu
        auto menu = this->m_mainLayer->getChildByID("bottom-menu");
        if (!menu || menu->getChildByID("hardest-button"_spr)) return;

        auto sprite = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_trophy_001.png",
            1.0f,
            CircleBaseColor::Green,
            CircleBaseSize::MediumAlt
        );

        auto btn = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(AutoHardestProfile::onHardestClick)
        );
        btn->setID("hardest-button"_spr);

        menu->addChild(btn);
        menu->updateLayout();
    }

    void onHardestClick(CCObject*) {
        if (!this->m_ownProfile) {
            FLAlertLayer::create(
                "Hardest Gracza",
                "Gra przechowuje lokalnie tylko Twoje ukończone poziomy.\nOtwórz własny profil, aby sprawdzić swojego hardesta!",
                "OK"
            )->show();
            return;
        }

        auto glm = GameLevelManager::sharedState();
        auto levelsDict = glm->m_onlineLevels;

        GJGameLevel* hardestLevel = nullptr;
        int maxWeight = -1;

        for (auto [key, level] : CCDictionaryExt<std::string, GJGameLevel*>(levelsDict)) {
            if (!level) continue;

            if (level->m_normalPercent.value() >= 100) {
                int weight = getDifficultyWeight(level);
                if (weight > maxWeight) {
                    maxWeight = weight;
                    hardestLevel = level;
                }
            }
        }

        if (!hardestLevel) {
            FLAlertLayer::create(
                "Twój Hardest",
                "Nie znaleziono żadnych ukończonych poziomów w pamięci gry.",
                "OK"
            )->show();
            return;
        }

        std::string message = fmt::format(
            "Twój najtrudniejszy ukończony poziom:\n<cg>{}</c>\n(<cy>{}</c>)",
            hardestLevel->m_levelName,
            getDifficultyName(hardestLevel)
        );

        FLAlertLayer::create("Twój Hardest", message, "OK")->show();
    }
};
