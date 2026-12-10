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

// 1. Замена лица на странице уровня (срабатывает поверх других модов)
class $modify(ImpossibleLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        if (!m_level) return true;
        int diffType = getCustomDifficulty(m_level->m_levelID);
        if (diffType == 0) return true;

        // Запускаем после всех остальных модов на сложности
        Loader::get()->queueInMainThread([this, diffType]() {
            if (!m_difficultySprite) return;

            // Прячем стандартное лицо и все дочерние элементы другого мода внутри него
            m_difficultySprite->setVisible(false);
            m_difficultySprite->setScale(0.f);

            // Прячем текст сложности (CRUEL / CASUAL / Demon) под лицом
            for (auto* child : CCArrayExt<CCNode*>(this->getChildren())) {
                if (auto* lbl = typeinfo_cast<CCLabelBMFont*>(child)) {
                    if (std::abs(lbl->getPositionX() - m_difficultySprite->getPositionX()) < 15.f &&
                        lbl->getPositionY() < m_difficultySprite->getPositionY() &&
                        lbl->getPositionY() > m_difficultySprite->getPositionY() - 55.f) {
                        lbl->setVisible(false);
                    }
                }
            }

            // Увеличили размер до 52.f и приподняли на +4.f
            if (auto customSpr = createScaledDifficultySprite(diffType, 52.f)) {
                customSpr->setPosition({
                    m_difficultySprite->getPositionX(),
                    m_difficultySprite->getPositionY() + 4.f
                });
                this->addChild(customSpr, 50);
            }
        });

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

        Loader::get()->queueInMainThread([this, diffType]() {
            if (!m_mainLayer) return;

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

                // Полностью скрываем старое лицо и подпись под ним
                foundDiff->setVisible(false);
                foundDiff->setScale(0.f);

                for (auto* sibling : CCArrayExt<CCNode*>(parent->getChildren())) {
                    if (auto* lbl = typeinfo_cast<CCLabelBMFont*>(sibling)) {
                        if (std::abs(lbl->getPositionX() - pos.x) < 15.f &&
                            lbl->getPositionY() < pos.y &&
                            lbl->getPositionY() > pos.y - 45.f) {
                            lbl->setVisible(false);
                        }
                    }
                }

                // Увеличили размер в списке до 42.f и приподняли на +3.f
                if (auto customSpr = createScaledDifficultySprite(diffType, 42.f)) {
                    customSpr->setPosition({pos.x, pos.y + 3.f});
                    parent->addChild(customSpr, 50);
                }
            }
        });
    }
};
