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
    82909033, // Nessus
    34057654, // Silent Circles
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

// Рекурсивно прячет все текстовые надписи (CRUEL, CASUAL, Demon и т.д.) в левой зоне сложности
void hideDifficultyLabelsRecursive(CCNode* root, float diffX, float diffY) {
    if (!root) return;
    for (auto* child : CCArrayExt<CCNode*>(root->getChildren())) {
        if (child->getID() == "custom-impossible-label") continue;

        if (auto* lbl = typeinfo_cast<CCLabelBMFont*>(child)) {
            CCPoint worldPos = root->convertToWorldSpace(lbl->getPosition());
            if (std::abs(worldPos.x - diffX) < 35.f && std::abs(worldPos.y - diffY) < 45.f) {
                lbl->setVisible(false);
                lbl->setScale(0.f);
            }
        }
        if (child->getChildrenCount() > 0) {
            hideDifficultyLabelsRecursive(child, diffX, diffY);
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

        Loader::get()->queueInMainThread([this, diffType]() {
            if (!m_difficultySprite) return;

            CCPoint worldDiffPos = this->convertToWorldSpace(m_difficultySprite->getPosition());
            hideDifficultyLabelsRecursive(this, worldDiffPos.x, worldDiffPos.y);

            m_difficultySprite->setVisible(false);
            m_difficultySprite->setScale(0.f);

            if (auto customSpr = createScaledDifficultySprite(diffType, 48.f)) {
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

// 2. Список уровней в поиске (LevelCell)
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
                CCPoint worldDiffPos = parent->convertToWorldSpace(pos);

                // Прячем стандартное лицо и ВСЕ чужие надписи (CRUEL / CASUAL / Demon)
                foundDiff->setVisible(false);
                foundDiff->setScale(0.f);
                hideDifficultyLabelsRecursive(m_mainLayer, worldDiffPos.x, worldDiffPos.y);

                // Оптимальный размер 34.f, чтобы не налезало на текст и монетки
                if (auto customSpr = createScaledDifficultySprite(diffType, 34.f)) {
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
                    label->setScale(0.19f);
                    label->setColor(diffType == 1 ? ccColor3B{255, 85, 85} : ccColor3B{200, 90, 255});
                    label->setPosition({pos.x, pos.y - 16.f});
                    parent->addChild(label, 51);
                }
            }
        });
    }
};
