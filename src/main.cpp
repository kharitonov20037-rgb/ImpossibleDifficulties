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
    82909033 // Nessus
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

// 1. Замена лица на странице самого уровня (без лишнего текста)
class $modify(ImpossibleLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        if (!m_level) return true;
        int diffType = getCustomDifficulty(m_level->m_levelID);
        if (diffType == 0) return true;

        Loader::get()->queueInMainThread([this, diffType]() {
            if (!m_difficultySprite) return;

            m_difficultySprite->setVisible(false);
            m_difficultySprite->setScale(0.f);

            for (auto* child : CCArrayExt<CCNode*>(this->getChildren())) {
                if (auto* lbl = typeinfo_cast<CCLabelBMFont*>(child)) {
                    if (std::abs(lbl->getPositionX() - m_difficultySprite->getPositionX()) < 15.f &&
                        lbl->getPositionY() < m_difficultySprite->getPositionY() &&
                        lbl->getPositionY() > m_difficultySprite->getPositionY() - 55.f) {
                        lbl->setVisible(false);
                    }
                }
            }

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

// 2. Замена лица и добавление аккуратной подписи в поиске (LevelCell)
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

                // Скрываем стандартное лицо
                foundDiff->setVisible(false);
                foundDiff->setScale(0.f);

                // Скрываем чужую надпись сложности (CASUAL / CRUEL / Demon и т.д.)
                for (auto* sibling : CCArrayExt<CCNode*>(parent->getChildren())) {
                    if (auto* lbl = typeinfo_cast<CCLabelBMFont*>(sibling)) {
                        if (std::abs(lbl->getPositionX() - pos.x) < 20.f &&
                            lbl->getPositionY() < pos.y &&
                            lbl->getPositionY() > pos.y - 45.f) {
                            lbl->setVisible(false);
                        }
                    }
                }

                // Ставим твоё лицо чуть выше (+6.f), чтобы освободить место снизу для текста
                if (auto customSpr = createScaledDifficultySprite(diffType, 38.f)) {
                    customSpr->setPosition({pos.x, pos.y + 6.f});
                    parent->addChild(customSpr, 50);
                }

                // Добавляем подпись в две строки, чтобы гарантированно влезала по ширине
                const char* cellText = (diffType == 1)
                    ? "Physically\nImpossible"
                    : "Theoretically\nImpossible";

                auto label = CCLabelBMFont::create(cellText, "bigFont.fnt");
                if (label) {
                    label->setAlignment(kCCTextAlignmentCenter);
                    label->setScale(0.20f);
                    label->setColor(diffType == 1 ? ccColor3B{255, 85, 85} : ccColor3B{200, 90, 255});
                    label->setPosition({pos.x, pos.y - 17.f});
                    parent->addChild(label, 51);
                }
            }
        });
    }
};
