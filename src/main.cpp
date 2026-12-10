#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <vector>
#include <algorithm>

using namespace geode::prelude;

// Твои ID уровней
const std::vector<int> PHYSICALLY_IMPOSSIBLE_IDS = {
    70943049,
    87813790,
    95987804
};

const std::vector<int> THEORETICALLY_IMPOSSIBLE_IDS = {
    12169905,
    76497771
};

// Проверяет сначала твои списки ID, а потом ручные переключения
int getCustomDifficulty(int levelID) {
    if (std::find(PHYSICALLY_IMPOSSIBLE_IDS.begin(), PHYSICALLY_IMPOSSIBLE_IDS.end(), levelID) != PHYSICALLY_IMPOSSIBLE_IDS.end()) {
        return 1; // Physically Impossible
    }
    if (std::find(THEORETICALLY_IMPOSSIBLE_IDS.begin(), THEORETICALLY_IMPOSSIBLE_IDS.end(), levelID) != THEORETICALLY_IMPOSSIBLE_IDS.end()) {
        return 2; // Theoretically Impossible
    }
    return Mod::get()->getSavedValue<int>(fmt::format("level_{}", levelID), 0);
}

void setCustomDifficulty(int levelID, int diffType) {
    Mod::get()->setSavedValue<int>(fmt::format("level_{}", levelID), diffType);
}

class $modify(ImpossibleLevelInfoLayer, LevelInfoLayer) {
    struct Fields {
        CCLabelBMFont* customDiffLabel = nullptr;
        CCSprite* customDiffSprite = nullptr;
    };

    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // Создаём независимое меню для кнопки переключения сложности
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 10);

        auto btnSprite = ButtonSprite::create("Imp", "goldFont.fnt", "GJ_button_04.png", 0.6f);
        auto toggleBtn = CCMenuItemSpriteExtra::create(
            btnSprite,
            this,
            menu_selector(ImpossibleLevelInfoLayer::onCycleDifficulty)
        );
        toggleBtn->setPosition({35.f, winSize.height / 2.f - 60.f});
        menu->addChild(toggleBtn);

        this->updateCustomDifficultyUI();
        return true;
    }

    void onCycleDifficulty(CCObject*) {
        if (!m_level) return;
        int id = m_level->m_levelID;
        int current = getCustomDifficulty(id);
        int next = (current + 1) % 3;
        setCustomDifficulty(id, next);
        this->updateCustomDifficultyUI();
    }

    void updateCustomDifficultyUI() {
        if (!m_level || !m_difficultySprite) return;

        int diffType = getCustomDifficulty(m_level->m_levelID);

        if (m_fields->customDiffSprite) {
            m_fields->customDiffSprite->removeFromParent();
            m_fields->customDiffSprite = nullptr;
        }
        if (m_fields->customDiffLabel) {
            m_fields->customDiffLabel->removeFromParent();
            m_fields->customDiffLabel = nullptr;
        }

        if (diffType == 0) {
            m_difficultySprite->setVisible(true);
            return;
        }

        m_difficultySprite->setVisible(false);

        const char* spriteName = (diffType == 1)
            ? "physically_impossible.png"_spr
            : "theoretically_impossible.png"_spr;

        const char* labelText = (diffType == 1)
            ? "Physically Impossible"
            : "Theoretically Impossible";

        // Загружаем спрайт из атласа Geode
        auto customSpr = CCSprite::createWithSpriteFrameName(spriteName);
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
