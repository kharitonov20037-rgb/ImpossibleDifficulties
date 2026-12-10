#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <vector>
#include <algorithm>

using namespace geode::prelude;

// 1. PUT YOUR LEVEL IDs IN THESE TWO LISTS (separated by commas):
const std::vector<int> PHYSICALLY_IMPOSSIBLE_IDS = {
    70943049, // Replace with real Level IDs
    87813790,
    95987804
};

const std::vector<int> THEORETICALLY_IMPOSSIBLE_IDS = {
    12169905, // Replace with real Level IDs
    76497771
};

// Checks your hardcoded lists first, then falls back to manual toggles
int getCustomDifficulty(int levelID) {
    if (std::find(PHYSICALLY_IMPOSSIBLE_IDS.begin(), PHYSICALLY_IMPOSSIBLE_IDS.end(), levelID) != PHYSICALLY_IMPOSSIBLE_IDS.end()) {
        return 1; // Physically Impossible
    }
    if (std::find(THEORETICALLY_IMPOSSIBLE_IDS.begin(), THEORETICALLY_IMPOSSIBLE_IDS.end(), levelID) != THEORETICALLY_IMPOSSIBLE_IDS.end()) {
        return 2; // Theoretically Impossible
    }
    return Mod::get()->getSavedValue<int>(fmt::format("level_{}", levelID), 0);
}
