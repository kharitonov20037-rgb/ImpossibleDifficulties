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

// Прячем картинку-надпись от мода More Difficulties (она является CCSprite, а не текстом!)
void hideMoreDifficultiesNodes(CCNode* container, CCPoint diffPos) {
    if (!container) return;
    for (auto* child : CCArrayExt<CCNode*>(container->getChildren())) {
        std::string id = child->getID();
        // Прячем любые ноды мода More Difficulties
        if (id.find("more_difficulties") != std::string::npos || id.find("more-difficulties") != std::string::npos) {
            child->setVisible(false);
            child->setScale(0.f);
            continue;
        }
        // Прячем отдельный CCSprite подписи (CRUEL / CASUAL), который стоит чуть ниже лица сложности
        if (auto* spr = typeinfo_cast<CCSprite*>(child)) {
            if (spr->getID() != "custom-impossible-face" &&
                std::abs(spr->getPositionX() - diffPos.x) < 12.f &&
                spr->getPositionY() < diffPos.y - 8.f &&
                spr->getPositionY() > diffPos.y - 35.f) {
                spr->setVisible(false);
                spr->setScale(0.f);
            }
        }
    }
}

// 1. Страница самого уровня (LevelInfoLayer)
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

        // Прячем стандартное лицо и всё внутри него
        m_difficultySprite->setVisible(false);
        m_difficultySprite->setScale(0.f);
        hideMoreDifficultiesNodes(this, pos);

        // Ставим твоё лицо нормального размера (44.f)
        if (auto customSpr = createScaledDifficultySprite(diffType, 44.f)) {
            customSpr->setID("custom-impossible-face");
            customSpr->setPosition({pos.x, pos.y + 4.f});
            this->addChild(customSpr, 50);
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

            // Скрываем стандартное лицо и надпись CRUEL/CASUAL от More Difficulties
            foundDiff->setVisible(false);
            foundDiff->setScale(0.f);
            hideMoreDifficultiesNodes(parent, pos);
            hideMoreDifficultiesNodes(m_mainLayer, parent->convertToNodeSpace(foundDiff->convertToWorldSpace({0.f, 0.f})));

            // Нормальный размер лица в списке (30.f)
            if (auto customSpr = createScaledDifficultySprite(diffType, 30.f)) {
                customSpr->setID("custom-impossible-face");
                customSpr->setPosition({pos.x, pos.y + 6.f});
                parent->addChild(customSpr, 50);
            }

            // Твоя подпись в две строки на месте убранного CRUEL/CASUAL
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
