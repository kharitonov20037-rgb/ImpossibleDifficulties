#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/LevelCell.hpp>
#include <vector>
#include <algorithm>

using namespace geode::prelude;

// Списки ID уровней
const std::vector<int> PHYSICALLY_IMPOSSIBLE_IDS = {
    70943049,
    87813790,
    95987804,
    82909033,
    34057654,
    10474067
};

const std::vector<int> THEORETICALLY_IMPOSSIBLE_IDS = {
    12169905,
    76497771
};

int getCustomDifficulty(int levelID) {
    if (std::find(PHYSICALLY_IMPOSSIBLE_IDS.begin(), PHYSICALLY_IMPOSSIBLE_IDS.end(), levelID) != PHYSICALLY_IMPOSSIBLE_IDS.end()) {
        return 1; // Physically Impossible
    }
    if (std::find(THEORETICALLY_IMPOSSIBLE_IDS.begin(), THEORETICALLY_IMPOSSIBLE_IDS.end(), levelID) != THEORETICALLY_IMPOSSIBLE_IDS.end()) {
        return 2; // Theoretically Impossible
    }
    return 0;
}

CCSprite* createScaledDifficultySprite(int diffType, bool isInfoLayer) {
    const char* spriteName = (diffType == 1)
        ? "physically_impossible.png"_spr
        : "theoretically_impossible.png"_spr;

    // На странице уровня (isInfoLayer = true) сделали поменьше, чтобы влезла подпись и не задело монетки
    float targetSize = 0.f;
    if (diffType == 1) {
        targetSize = isInfoLayer ? 31.f : 28.f;
    } else {
        targetSize = isInfoLayer ? 42.f : 37.f;
    }

    auto spr = CCSprite::create(spriteName);
    if (spr && spr->getContentSize().width > 0.f) {
        float maxSide = std::max(spr->getContentSize().width, spr->getContentSize().height);
        spr->setScale(targetSize / maxSide);
    }
    return spr;
}

// Прячем ТОЛЬКО ноды мода More Difficulties, не трогая монетки
void hideMoreDifficultiesNodes(CCNode* container) {
    if (!container) return;
    for (auto* child : CCArrayExt<CCNode*>(container->getChildren())) {
        std::string id = child->getID();
        if (id.find("more_difficulties") != std::string::npos || id.find("more-difficulties") != std::string::npos) {
            child->setVisible(false);
            child->setScale(0.f);
        }
    }
}

// 1. Страница самого уровня с кнопками комментариев (LevelInfoLayer)
class $modify(ImpossibleLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        if (!m_level) return true;
        int diffType = getCustomDifficulty(m_level->m_levelID);
        if (diffType == 0) return true;

        this->scheduleOnce(schedule_selector(ImpossibleLevelInfoLayer::applyCustomInfoDiff), 0.02f);
        return true;
    }

    void applyCustomInfoDiff(float) {
        if (!m_level || !m_difficultySprite) return;
        int diffType = getCustomDifficulty(m_level->m_levelID);
        if (diffType == 0) return;

        CCPoint pos = m_difficultySprite->getPosition();

        m_difficultySprite->setVisible(false);
        m_difficultySprite->setScale(0.f);
        hideMoreDifficultiesNodes(this);

        // Ставим уменьшенное лицо чуть выше (+11.f), чтобы освободить место под надпись
        if (auto customSpr = createScaledDifficultySprite(diffType, true)) {
            customSpr->setID("custom-impossible-face");
            customSpr->setPosition({pos.x, pos.y + 11.f});
            this->addChild(customSpr, 50);
        }

        // Добавляем подпись сложности (как HARD на первом скриншоте), но аккуратно над монетками
        const char* infoText = (diffType == 1)
            ? "Physically\nImpossible"
            : "Theoretically\nImpossible";

        auto label = CCLabelBMFont::create(infoText, "bigFont.fnt");
        if (label) {
            label->setID("custom-impossible-info-label");
            label->setAlignment(kCCTextAlignmentCenter);
            label->setScale(0.22f);
            label->setColor(diffType == 1 ? ccColor3B{255, 85, 85} : ccColor3B{200, 90, 255});
            label->setPosition({pos.x, pos.y - 12.f});
            this->addChild(label, 51);
        }
    }
};

// 2. Список уровней в поиске (LevelCell)
class $modify(ImpossibleLevelCell, LevelCell) {
    void loadFromLevel(GJGameLevel* level) {
        LevelCell::loadFromLevel(level);

        if (!level || !m_mainLayer) return;
        int diffType = getCustomDifficulty(level->m_levelID);
        if (diffType == 0) return;

        this->scheduleOnce(schedule_selector(ImpossibleLevelCell::applyCustomCellDiff), 0.02f);
    }

    void applyCustomCellDiff(float) {
        if (!m_level || !m_mainLayer) return;
        int diffType = getCustomDifficulty(m_level->m_levelID);
        if (diffType == 0) return;

        GJDifficultySprite* foundDiff = nullptr;
        for (auto* child : CCArrayExt<CCNode*>(m_mainLayer->getChildren())) {
            if (auto* diffSpr = typeinfo_cast<GJDifficultySprite*>(child)) {
                foundDiff = diffSpr;
                break;
            }
            if (child->getChildrenCount() > 0) {
                for (auto* sub : CCArrayExt<CCNode*>(child->getChildren())) {
                    if (auto* diffSpr = typeinfo_cast<GJDifficultySprite*>(sub)) {
                        foundDiff = diffSpr;
                        break;
                    }
                }
            }
            if (foundDiff) break;
        }

        if (foundDiff) {
            CCNode* parent = foundDiff->getParent();
            CCPoint pos = foundDiff->getPosition();

            foundDiff->setVisible(false);
            foundDiff->setScale(0.f);
            hideMoreDifficultiesNodes(parent);
            hideMoreDifficultiesNodes(m_mainLayer);

            if (auto customSpr = createScaledDifficultySprite(diffType, false)) {
                customSpr->setID("custom-impossible-face");
                customSpr->setPosition({pos.x, pos.y + 7.f});
                parent->addChild(customSpr, 50);
            }

            const char* cellText = (diffType == 1)
                ? "Physically\nImpossible"
                : "Theoretically\nImpossible";

            auto label = CCLabelBMFont::create(cellText, "bigFont.fnt");
            if (label) {
                label->setID("custom-impossible-label");
                label->setAlignment(kCCTextAlignmentCenter);
                label->setScale(0.18f);
                label->setColor(diffType == 1 ? ccColor3B{255, 85, 85} : ccColor3B{200, 90, 255});
                label->setPosition({pos.x, pos.y - 14.f});
                parent->addChild(label, 51);
            }
        }
    }
};
