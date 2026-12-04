#include <Geode/Geode.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include <Geode/utils/web.hpp>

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
    struct Fields {
        EventListener<web::WebTask> m_listener;
    };

    void loadPageFromUserInfo(GJUserScore* score) {
        ProfilePage::loadPageFromUserInfo(score);

        // Usunięto blokadę m_ownProfile – przycisk pojawia się teraz u każdego gracza!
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
        // 1. Jeśli to Twój profil – sprawdzamy lokalnie wszystkie Twoje poziomy
        if (this->m_ownProfile) {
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
                FLAlertLayer::create("Twój Hardest", "Nie znaleziono ukończonych poziomów w pamięci gry.", "OK")->show();
                return;
            }

            std::string message = fmt::format(
                "Twój najtrudniejszy ukończony poziom:\n<cg>{}</c>\n(<cy>{}</c>)",
                hardestLevel->m_levelName,
                getDifficultyName(hardestLevel)
            );
            FLAlertLayer::create("Twój Hardest", message, "OK")->show();
            return;
        }

        // 2. Jeśli to profil innego gracza – sprawdzamy bazę AREDL po ID konta
        if (!this->m_score || this->m_score->m_accountID <= 0) {
            FLAlertLayer::create("Hardest Gracza", "Ten gracz nie posiada konta online.", "OK")->show();
            return;
        }

        std::string playerName = this->m_score->m_userName;
        std::string url = fmt::format("https://aredl.net{}", this->m_score->m_accountID);

        m_fields->m_listener.bind([playerName](web::WebTask::Event* e) {
            if (web::WebResponse* res = e->getValue()) {
                if (!res->ok()) {
                    FLAlertLayer::create(
                        "Hardest Gracza",
                        fmt::format("Gracz <cy>{}</c> nie ma zapisanych rekordów na liście Extreme Demonów (AREDL).", playerName),
                        "OK"
                    )->show();
                    return;
                }

                auto jsonRes = res->json();
                if (jsonRes.isOk()) {
                    auto json = jsonRes.unwrap();
                    if (json.contains("records") && json["records"].isArray() && json["records"].size() > 0) {
                        // Pierwszy rekord na liście AREDL to zawsze najtrudniejszy poziom gracza
                        auto hardestName = json["records"][0]["level"]["name"].asString().unwrapOr("Nieznany");
                        FLAlertLayer::create(
                            "Hardest Gracza",
                            fmt::format("Najtrudniejszy Extreme Demon gracza <cy>{}</c>:\n<cg>{}</c>", playerName, hardestName),
                            "OK"
                        )->show();
                        return;
                    }
                }

                FLAlertLayer::create(
                    "Hardest Gracza",
                    fmt::format("Brak zatwierdzonych rekordów dla <cy>{}</c> w bazie AREDL.", playerName),
                    "OK"
                )->show();
            }
        });

        auto req = web::WebRequest();
        m_fields->m_listener.setFilter(req.get(url));
    }
};
