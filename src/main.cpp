#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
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

class $modify(ImpossibleLevelInfoLayer, LevelInfoLayer) {
    struct Fields {
        CCLabelBMFont* customDiffLabel = nullptr;
        CCSprite* customDiffSprite = nullptr;
    };

    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        this->updateCustomDifficultyUI();
        return true;
    }

    void updateCustomDifficultyUI() {
        if (!m_level || !m_difficultySprite) return;

        int diffType = getCustomDifficulty(m_level->m_levelID);
        if (diffType == 0) return;

        // Прячем стандартную иконку сложности и стандартную подпись под ней
        m_difficultySprite->setVisible(false);
        for (auto* child : CCArrayExt<CCNode*>(this->getChildren())) {
            if (auto* lbl = typeinfo_cast<CCLabelBMFont*>(child)) {
                if (std::abs(lbl->getPositionX() - m_difficultySprite->getPositionX()) < 5.f &&
                    lbl->getPositionY() < m_difficultySprite->getPositionY() &&
                    lbl->getPositionY() > m_difficultySprite->getPositionY() - 50.f) {
                    lbl->setVisible(false);
                }
            }
        }

        const char* spriteName = (diffType == 1)
            ? "physically_impossible.png"_spr
            : "theoretically_impossible.png"_spr;

        const char* labelText = (diffType == 1)
            ? "Physically Impossible"
            : "Theoretically Impossible";

        // Загружаем картинку из resources/files
        auto customSpr = CCSprite::create(spriteName);
        if (customSpr) {
            customSpr->setPosition(m_difficultySprite->getPosition());
            this->addChild(customSpr, m_difficultySprite->getZOrder());
            m_fields->customDiffSprite = customSpr;
        }

        auto label = CCLabelBMFont::create(labelText, "bigFont.fnt");
        if (label) {
            label->setScale(0.32f);
            label->setColor(diffType == 1 ? ccColor3B{255, 70, 70} : ccColor3B{190, 70, 255});
            label->setPosition({
                m_difficultySprite->getPositionX(),
                m_difficultySprite->getPositionY() - 32.f
            });
            this->addChild(label, m_difficultySprite->getZOrder() + 1);
            m_fields->customDiffLabel = label;
        }
    }
};
