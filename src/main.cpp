#include <Geode/Geode.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include <unordered_map>
#include <vector>
#include <string>
#include <algorithm>

using namespace geode::prelude;

namespace {
    // Dokładniejsze oceny dla konkretnych ID poziomów (wyższa liczba = trudniejszy poziom)
    const std::unordered_map<int, double> CUSTOM_RATINGS = {
        {10565740, 24.5}, // Bloodbath (trudniejszy Extreme Demon)
        {3979721,  20.2}, // Cataclysm (łatwiejszy Extreme Demon)
        {5155022,  16.8}, // Acropolis (Insane Demon)
        {13519,    10.1}, // The Nightmare (łatwy Easy Demon)
        {128,       8.9}, // trudniejszy Insane
        {129,       8.2}  // łatwiejszy Insane
    };

    double getExactDifficulty(GJGameLevel* level) {
        if (!level) return 0.0;

        auto it = CUSTOM_RATINGS.find(level->m_levelID);
        if (it != CUSTOM_RATINGS.end()) {
            return it->second;
        }

        if (level->m_demon > 0) {
            switch (level->m_demonDifficulty) {
                case 3:  return 11.0; // Easy Demon
                case 4:  return 13.0; // Medium Demon
                case 5:  return 15.0; // Hard Demon
                case 6:  return 17.0; // Insane Demon
                case 10: return 21.0; // Extreme Demon
                default: return 11.0;
            }
        }

        if (level->m_autoLevel) return 1.0;

        double base = static_cast<double>(std::max(1, level->m_difficulty + 3));
        double starBonus = static_cast<double>(std::max(0, level->m_stars)) * 0.1;
        return base + starBonus;
    }

    std::string getDifficultyLabel(GJGameLevel* level) {
        if (!level) return "Nieznana";
        if (level->m_demon > 0) {
            switch (level->m_demonDifficulty) {
                case 3:  return "Easy Demon";
                case 4:  return "Medium Demon";
                case 5:  return "Hard Demon";
                case 6:  return "Insane Demon";
                case 10: return "Extreme Demon";
                default: return "Demon";
            }
        }
        if (level->m_autoLevel) return "Auto";
        switch (level->m_difficulty) {
            case 1: return "Easy";
            case 2: return "Normal";
            case 3: return "Hard";
            case 4: return "Harder";
            case 5: return "Insane";
            default: return "N/A";
        }
    }

    struct StatsResult {
        GJGameLevel* hardestLevel = nullptr;
        std::string hardestName = "Brak poziomów";
        std::string hardestDiff = "-";
        double hardestScore = 0.0;
        double averageScore = 0.0;
        int count = 0;
    };

    StatsResult analyzeCompletedLevels() {
        StatsResult result;
        auto* glm = GameLevelManager::sharedState();
        if (!glm) return result;

        auto* saved = glm->getSavedLevels(false);
        if (!saved) return result;

        double sum = 0.0;

        for (auto* obj : CCArrayExt<GJGameLevel*>(saved)) {
            if (!obj || obj->m_normalPercent < 100) continue;

            double score = getExactDifficulty(obj);
            sum += score;
            result.count++;

            if (score > result.hardestScore || result.hardestLevel == nullptr) {
                result.hardestScore = score;
                result.hardestLevel = obj;
                result.hardestName = std::string(obj->m_levelName);
                result.hardestDiff = getDifficultyLabel(obj);
            }
        }

        if (result.count > 0) {
            result.averageScore = sum / static_cast<double>(result.count);
        }
        return result;
    }

    std::string compareWithLevel(const StatsResult& stats, GJGameLevel* otherLevel) {
        if (!stats.hardestLevel || !otherLevel) {
            return "Brakuje poziomu do porównania.";
        }

        double otherScore = getExactDifficulty(otherLevel);
        std::string otherName = std::string(otherLevel->m_levelName);
        std::string otherDiff = getDifficultyLabel(otherLevel);

        if (stats.hardestScore > otherScore) {
            return fmt::format(
                "Trudniejszy jest <cg>{}</c> ({}, {:.1f}) niż <cy>{}</cy> ({}, {:.1f}).",
                stats.hardestName, stats.hardestDiff, stats.hardestScore,
                otherName, otherDiff, otherScore
            );
        }
        if (otherScore > stats.hardestScore) {
            return fmt::format(
                "Trudniejszy jest <cy>{}</cy> ({}, {:.1f}) niż <cg>{}</c> ({}, {:.1f}).",
                otherName, otherDiff, otherScore,
                stats.hardestName, stats.hardestDiff, stats.hardestScore
            );
        }
        return fmt::format(
            "<cg>{}</c> i <cy>{}</c> mają ten sam wynik ({:.1f}).",
            stats.hardestName, otherName, stats.hardestScore
        );
    }
}

class $modify(MyProfilePage, ProfilePage) {
    bool init(int accountID, bool ownProfile) {
        if (!ProfilePage::init(accountID, ownProfile)) return false;

        auto menu = this->getChildByIDRecursive("left-menu");
        if (!menu) return true;

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_demonIcon_001.png");
        if (!sprite) return true;
        sprite->setScale(1.1f);

        auto btn = CCMenuItemExt::createSpriteExtra(
            sprite,
            [this](CCMenuItemSpriteExtra* sender) {
                std::string playerName = this->m_score ? std::string(this->m_score->m_userName) : "Gracz";
                auto stats = analyzeCompletedLevels();

                // Przykładowe porównanie z poziomem zapisanym w GameLevelManager (np. ID 128)
                auto* glm = GameLevelManager::sharedState();
                GJGameLevel* sampleTarget = glm ? glm->getSavedLevel(128) : nullptr;
                std::string comparison = sampleTarget
                    ? compareWithLevel(stats, sampleTarget)
                    : "Brak wybranego poziomu do porównania.";

                FLAlertLayer::create(
                    "Hardest i Średnia",
                    fmt::format(
                        "Gracz: <cg>{}</c>\n"
                        "Hardest: <cy>{}</c> ({}, {:.1f})\n"
                        "Średnia: <co>{:.2f}</co> (z {} ukończonych)\n\n"
                        "{}",
                        playerName,
                        stats.hardestName,
                        stats.hardestDiff,
                        stats.hardestScore,
                        stats.averageScore,
                        stats.count,
                        comparison
                    ),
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
