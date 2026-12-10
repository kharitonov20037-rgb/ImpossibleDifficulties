#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/GJDifficultySprite.hpp>

using namespace geode::prelude;

// Helper function to get saved custom difficulty for a level ID
// 0 = Default, 1 = Physically Impossible, 2 = Theoretically Impossible
int getCustomDifficulty(int levelID) {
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

        // Add a button on the left side menu to cycle impossible difficulties
        auto btnSprite = CCSprite::createWithSpriteFrameName("GJ_starBtn_001.png");
        btnSprite->setScale(0.75f);

        auto toggleBtn = CCMenuItemSpriteExtra::create(
            btnSprite,
            this,
            menu_selector(ImpossibleLevelInfoLayer::onCycleDifficulty)
        );

        if (auto leftMenu = this->getChildByID("left-side-menu")) {
            leftMenu->addChild(toggleBtn);
            leftMenu->updateLayout();
        }

        this->updateCustomDifficultyUI();
        return true;
    }

    void onCycleDifficulty(CCObject*) {
        int id = m_level->m_levelID;
        int current = getCustomDifficulty(id);
        int next = (current + 1) % 3; // Cycles 0 -> 1 -> 2 -> 0
        setCustomDifficulty(id, next);
        this->updateCustomDifficultyUI();
    }

    void updateCustomDifficultyUI() {
        int diffType = getCustomDifficulty(m_level->m_levelID);

        // Clean up previous custom sprite/label if they exist
        if (m_fields->customDiffSprite) {
            m_fields->customDiffSprite->removeFromParent();
            m_fields->customDiffSprite = nullptr;
        }
        if (m_fields->customDiffLabel) {
            m_fields->customDiffLabel->removeFromParent();
            m_fields->customDiffLabel = nullptr;
        }

        if (!m_difficultySprite) return;

        if (diffType == 0) {
            // Restore original Geometry Dash difficulty face
            m_difficultySprite->setVisible(true);
            return;
        }

        // Hide original difficulty sprite and overlay custom sprite
        m_difficultySprite->setVisible(false);

        const char* spriteName = (diffType == 1)
            ? "physically_impossible.png"_spr
            : "theoretically_impossible.png"_spr;

        const char* labelText = (diffType == 1)
            ? "Physically Impossible"
            : "Theoretically Impossible";

        auto customSpr = CCSprite::create(spriteName);
        if (customSpr) {
            customSpr->setPosition(m_difficultySprite->getPosition());
            this->addChild(customSpr, m_difficultySprite->getZOrder());
            m_fields->customDiffSprite = customSpr;
        }

        auto label = CCLabelBMFont::create(labelText, "bigFont.fnt");
        label->setScale(0.35f);
        label->setColor(diffType == 1 ? ccColor3B{255, 80, 80} : ccColor3B{180, 80, 255});
        label->setPosition({
            m_difficultySprite->getPositionX(),
            m_difficultySprite->getPositionY() - 32.f
        });
        this->addChild(label, m_difficultySprite->getZOrder() + 1);
        m_fields->customDiffLabel = label;
    }
};
