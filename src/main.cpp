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
    95987804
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

// Общая функция для создания и подгонки размера кастомного лица
CCSprite* createScaledDifficultySprite(int diffType, float targetSize) {
    const char* spriteName = (diffType == 1)
        ? "physically_impossible.png"_spr
        : "theoretically_impossible.png"_spr;

    auto spr = CCSprite::create(spriteName);
    if (spr && spr->getContentSize().width > 0.f) {
        float maxSide = std::max(spr->getContentSize().width, spr->getContentSize().height);
        spr->setScale(targetSize / maxSide);
    }
    return spr;
}

// 1. Замена лица на странице самого уровня
class $modify(ImpossibleLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        if (!m_level || !m_difficultySprite) return true;

        int diffType = getCustomDifficulty(m_level->m_levelID);
        if (diffType == 0) return true;

        m_difficultySprite->setVisible(false);

        // Стандартное лицо на странице уровня имеет размер ~36-40 точек
        if (auto customSpr = createScaledDifficultySprite(diffType, 38.f)) {
            customSpr->setPosition(m_difficultySprite->getPosition());
            this->addChild(customSpr, m_difficultySprite->getZOrder());
        }

        return true;
    }
};

// 2. Замена лица в общем списке поиска уровней
class $modify(ImpossibleLevelCell, LevelCell) {
    void loadFromLevel(GJGameLevel* level) {
        LevelCell::loadFromLevel(level);

        if (!level || !m_mainLayer) return;

        int diffType = getCustomDifficulty(level->m_levelID);
        if (diffType == 0) return;

        // Ищем стандартный спрайт сложности внутри ячейки списка (обычно слева по X ~ 32)
        GJDifficultySprite* foundDiff = nullptr;
        for (auto* child : CCArrayExt<CCNode*>(m_mainLayer->getChildren())) {
            if (auto* diffSpr = typeinfo_cast<GJDifficultySprite*>(child)) {
                foundDiff = diffSpr;
                break;
            }
            // В некоторых версиях GD иконка лежит внутри контейнера m_mainLayer -> child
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
            foundDiff->setVisible(false);
            // В списке поиска иконка чуть меньше (~30 точек)
            if (auto customSpr = createScaledDifficultySprite(diffType, 30.f)) {
                customSpr->setPosition(foundDiff->getPosition());
                foundDiff->getParent()->addChild(customSpr, foundDiff->getZOrder());
            }
        }
    }
};
