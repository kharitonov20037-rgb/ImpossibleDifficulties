#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/LevelCell.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/base64.hpp>
#include <vector>
#include <algorithm>
#include <set>

using namespace geode::prelude;

static std::set<int> g_physicallyIDs = {70943049, 87813790, 95987804, 82909033, 34057654, 10474067};
static std::set<int> g_theoreticallyIDs = {12169905, 76497771};
static bool g_fetchedFromGithub = false;

int getCustomDifficulty(int levelID) {
    if (g_physicallyIDs.count(levelID)) return 1;
    if (g_theoreticallyIDs.count(levelID)) return 2;
    return 0;
}

void saveListsToLocalCache() {
    matjson::Value root = matjson::Value::object();
    std::vector<matjson::Value> physArr, theoArr;
    for (int id : g_physicallyIDs) physArr.push_back(id);
    for (int id : g_theoreticallyIDs) theoArr.push_back(id);
    root["physically"] = physArr;
    root["theoretically"] = theoArr;
    Mod::get()->setSavedValue("cached_levels_json", root.dump());
}

void loadListsFromJsonString(const std::string& jsonStr) {
    auto parsed = matjson::parse(jsonStr);
    if (!parsed.isOk()) return;
    auto root = parsed.unwrap();
    if (root.contains("physically") && root["physically"].isArray()) {
        g_physicallyIDs.clear();
        for (auto& v : root["physically"].asArray().unwrap()) {
            if (v.isNumber()) g_physicallyIDs.insert(static_cast<int>(v.asInt().unwrap()));
        }
    }
    if (root.contains("theoretically") && root["theoretically"].isArray()) {
        g_theoreticallyIDs.clear();
        for (auto& v : root["theoretically"].asArray().unwrap()) {
            if (v.isNumber()) g_theoreticallyIDs.insert(static_cast<int>(v.asInt().unwrap()));
        }
    }
}

std::string getTargetRepo() {
    std::string repo = Mod::get()->getSettingValue<std::string>("github-repo");
    if (repo.empty() || repo.find("ТВОЙ_ЛОГИН") != std::string::npos) {
        return "kharitonov2003/ImpossibleDifficulties";
    }
    return repo;
}
void fetchLevelsFromGithub() {
    std::string url = fmt::format("https://githubusercontent.com{}/main/levels.json", getTargetRepo());
    async::spawn(web::WebRequest().get(url), [](web::WebResponse res) {
        if (res.ok()) {
            auto text = res.string().unwrapOr("");
            if (!text.empty()) {
                loadListsFromJsonString(text);
                saveListsToLocalCache();
            }
        }
    });
}

void pushLevelsToGithub(std::function<void(bool)> callback) {
    std::string repo = getTargetRepo();
    std::string token = Mod::get()->getSettingValue<std::string>("github-token");
    if (repo.empty() || token.empty()) {
        if (callback) callback(false);
        return;
    }

    std::string apiUrl = fmt::format("https://github.com{}/contents/levels.json", repo);

    auto getReq = web::WebRequest()
        .header("Authorization", fmt::format("Bearer {}", token))
        .header("User-Agent", "Geode-ImpossibleDifficulties")
        .get(apiUrl);

    async::spawn(std::move(getReq), [apiUrl, token, callback](web::WebResponse res) {
        if (!res.ok()) {
            if (callback) callback(false);
            return;
        }
        auto parsed = res.json();
        if (!parsed.isOk() || !parsed.unwrap().contains("sha")) {
            if (callback) callback(false);
            return;
        }
        std::string sha = parsed.unwrap()["sha"].asString().unwrapOr("");

        matjson::Value root = matjson::Value::object();
        std::vector<matjson::Value> physArr, theoArr;
        for (int id : g_physicallyIDs) physArr.push_back(id);
        for (int id : g_theoreticallyIDs) theoArr.push_back(id);
        root["physically"] = physArr;
        root["theoretically"] = theoArr;

        std::string newJson = root.dump(2);
        std::string encodedContent = base64::encode(newJson);

        matjson::Value body = matjson::Value::object();
        body["message"] = "Update impossible levels list from GD";
        body["content"] = encodedContent;
        body["sha"] = sha;

        auto putReq = web::WebRequest()
            .header("Authorization", fmt::format("Bearer {}", token))
            .header("User-Agent", "Geode-ImpossibleDifficulties")
            .bodyJSON(body)
            .put(apiUrl);

        async::spawn(std::move(putReq), [callback](web::WebResponse putRes) {
            if (callback) callback(putRes.ok());
        });
    });
}

CCSprite* createScaledDifficultySprite(int diffType, bool isInfoLayer) {
    const char* spriteName = (diffType == 1)
        ? "physically_impossible.png"_spr
        : "theoretically_impossible.png"_spr;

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
class ImpossibleRateHelper : public CCNode {
public:
    int m_levelID = 0;
    std::function<void()> m_callback;
    FLAlertLayer* m_alert = nullptr;

    static ImpossibleRateHelper* create(int levelID, std::function<void()> cb) {
        auto ret = new ImpossibleRateHelper();
        ret->m_levelID = levelID;
        ret->m_callback = std::move(cb);
        ret->autorelease();
        return ret;
    }

    void showPopup() {
        auto alert = FLAlertLayer::create(
            nullptr,
            "Rate Impossible Level",
            "\n\n\n\n",
            "Close",
            nullptr,
            280.f
        );
        m_alert = alert;
        alert->addChild(this);

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({winSize.width / 2.f, winSize.height / 2.f - 5.f});
        alert->m_mainLayer->addChild(menu, 10);

        // Кнопка 1: Physically Impossible
        auto physSpr = createScaledDifficultySprite(1, true);
        if (!physSpr) physSpr = CCSprite::createWithSpriteFrameName("GJ_starBtn_001.png");
        auto physBtn = CCMenuItemSpriteExtra::create(physSpr, this, menu_selector(ImpossibleRateHelper::onSelectPhys));
        physBtn->setPosition({-85.f, 15.f});
        menu->addChild(physBtn);

        auto physLbl = CCLabelBMFont::create("Physically\nImpossible", "bigFont.fnt");
        physLbl->setAlignment(kCCTextAlignmentCenter);
        physLbl->setScale(0.24f);
        physLbl->setColor({255, 85, 85});
        physLbl->setPosition({-85.f, -20.f});
        menu->addChild(physLbl);

        // Кнопка 2: Theoretically Impossible
        auto theoSpr = createScaledDifficultySprite(2, true);
        if (!theoSpr) theoSpr = CCSprite::createWithSpriteFrameName("GJ_starBtn_001.png");
        auto theoBtn = CCMenuItemSpriteExtra::create(theoSpr, this, menu_selector(ImpossibleRateHelper::onSelectTheo));
        theoBtn->setPosition({0.f, 15.f});
        menu->addChild(theoBtn);

        auto theoLbl = CCLabelBMFont::create("Theoretically\nImpossible", "bigFont.fnt");
        theoLbl->setAlignment(kCCTextAlignmentCenter);
        theoLbl->setScale(0.24f);
        theoLbl->setColor({200, 90, 255});
        theoLbl->setPosition({0.f, -20.f});
        menu->addChild(theoLbl);

        // Кнопка 3: Remove Rate
        auto unrateSpr = CCSprite::createWithSpriteFrameName("GJ_deleteIcon_001.png");
        auto unrateBtn = CCMenuItemSpriteExtra::create(unrateSpr, this, menu_selector(ImpossibleRateHelper::onSelectNone));
        unrateBtn->setPosition({85.f, 15.f});
        menu->addChild(unrateBtn);

        auto noneLbl = CCLabelBMFont::create("Remove\nRate", "bigFont.fnt");
        noneLbl->setAlignment(kCCTextAlignmentCenter);
        noneLbl->setScale(0.24f);
        noneLbl->setPosition({85.f, -20.f});
        menu->addChild(noneLbl);

        alert->show();
    }

    void applySelection(int choice) {
        g_physicallyIDs.erase(m_levelID);
        g_theoreticallyIDs.erase(m_levelID);
        if (choice == 1) g_physicallyIDs.insert(m_levelID);
        if (choice == 2) g_theoreticallyIDs.insert(m_levelID);

        saveListsToLocalCache();
        if (m_callback) m_callback();

        std::string token = Mod::get()->getSettingValue<std::string>("github-token");
        if (token.empty()) {
            FLAlertLayer::create("Локально сохранено", "Чтобы оценку увидели ВСЕ игроки, вставь GitHub Token в настройки мода в Geode.", "OK")->show();
        } else {
            std::string statusName = (choice == 1) ? "Physically Impossible" : (choice == 2 ? "Theoretically Impossible" : "Оценка снята");
            Notification::create(fmt::format("Отправляю на GitHub: {}...", statusName), NotificationIcon::Loading)->show();
            pushLevelsToGithub([statusName](bool success) {
                if (success) {
                    Notification::create(fmt::format("Готово! Теперь для всех: {}", statusName), NotificationIcon::Success)->show();
                } else {
                    Notification::create("Ошибка GitHub! Проверь Token в настройках мода.", NotificationIcon::Error)->show();
                }
            });
        }

        if (m_alert) {
            m_alert->keyBackClicked();
        }
    }

    void onSelectPhys(CCObject*) { applySelection(1); }
    void onSelectTheo(CCObject*) { applySelection(2); }
    void onSelectNone(CCObject*) { applySelection(0); }
};

class $modify(ImpossibleMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        if (!g_fetchedFromGithub) {
            g_fetchedFromGithub = true;
            std::string cached = Mod::get()->getSavedValue<std::string>("cached_levels_json", "");
            if (!cached.empty()) loadListsFromJsonString(cached);
            fetchLevelsFromGithub();
        }
        return true;
    }
};

class $modify(ImpossibleMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        if (!g_fetchedFromGithub) {
            g_fetchedFromGithub = true;
            std::string cached = Mod::get()->getSavedValue<std::string>("cached_levels_json", "");
            if (!cached.empty()) loadListsFromJsonString(cached);
            fetchLevelsFromGithub();
        }
        return true;
    }
};
class $modify(ImpossibleLevelInfoLayer, LevelInfoLayer) {
    struct Fields {
        CCSprite* customSpr = nullptr;
        CCLabelBMFont* customLabel = nullptr;
    };

    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        std::string token = Mod::get()->getSettingValue<std::string>("github-token");
        std::string userName = GJAccountManager::sharedState()->m_username;
        if (!token.empty() || userName == "A3980Gamer") {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            auto adminMenu = CCMenu::create();
            adminMenu->setPosition({0.f, 0.f});
            this->addChild(adminMenu, 60);

            auto btnSpr = ButtonSprite::create("Rate Imp", "goldFont.fnt", "GJ_button_01.png", 0.55f);
            auto rateBtn = CCMenuItemSpriteExtra::create(
                btnSpr,
                this,
                menu_selector(ImpossibleLevelInfoLayer::onAdminRate)
            );
            rateBtn->setPosition({50.f, winSize.height - 55.f});
            adminMenu->addChild(rateBtn);
        }

        this->scheduleOnce(schedule_selector(ImpossibleLevelInfoLayer::applyCustomInfoDiff), 0.02f);
        return true;
    }

        void onAdminRate(CCObject*) {
        if (!m_level) return;
        int id = m_level->m_levelID;
        if (id <= 0) {
            FLAlertLayer::create("Ошибка", "Этот уровень ещё не выложен на серверы GD (ID = 0).", "OK")->show();
            return;
        }
        if (auto helper = ImpossibleRateHelper::create(id, [this]() {
            this->applyCustomInfoDiff(0.f);
        })) {
            helper->showPopup();
        }
    }

    void applyCustomInfoDiff(float) {
        if (!m_level || !m_difficultySprite) return;

        if (m_fields->customSpr) {
            m_fields->customSpr->removeFromParent();
            m_fields->customSpr = nullptr;
        }
        if (m_fields->customLabel) {
            m_fields->customLabel->removeFromParent();
            m_fields->customLabel = nullptr;
        }

        int diffType = getCustomDifficulty(m_level->m_levelID);
        if (diffType == 0) {
            m_difficultySprite->setVisible(true);
            m_difficultySprite->setScale(1.f);
            return;
        }

        CCPoint pos = m_difficultySprite->getPosition();
        m_difficultySprite->setVisible(false);
        m_difficultySprite->setScale(0.f);
        hideMoreDifficultiesNodes(this);

        if (auto customSpr = createScaledDifficultySprite(diffType, true)) {
            customSpr->setID("custom-impossible-face");
            customSpr->setPosition({pos.x, pos.y + 11.f});
            this->addChild(customSpr, 50);
            m_fields->customSpr = customSpr;
        }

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
            m_fields->customLabel = label;
        }
    }
};

class $modify(ImpossibleLevelCell, LevelCell) {
    void loadFromLevel(GJGameLevel* level) {
        LevelCell::loadFromLevel(level);
        if (!level || !m_mainLayer) return;
        if (getCustomDifficulty(level->m_levelID) == 0) return;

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

class $modify(ImpossibleSearchLayer, LevelSearchLayer) {
    bool init(int type) {
        if (!LevelSearchLayer::init(type)) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto searchMenu = CCMenu::create();
        searchMenu->setPosition({0.f, 0.f});
        this->addChild(searchMenu, 50);

        auto physSpr = createScaledDifficultySprite(1, false);
        if (!physSpr) physSpr = CCSprite::createWithSpriteFrameName("GJ_starBtn_001.png");
        auto physBtn = CCMenuItemSpriteExtra::create(
            physSpr,
            this,
            menu_selector(ImpossibleSearchLayer::onSearchPhysically)
        );
        physBtn->setPosition({35.f, winSize.height - 65.f});
        searchMenu->addChild(physBtn);

        auto theoSpr = createScaledDifficultySprite(2, false);
        if (!theoSpr) theoSpr = CCSprite::createWithSpriteFrameName("GJ_starBtn_001.png");
        auto theoBtn = CCMenuItemSpriteExtra::create(
            theoSpr,
            this,
            menu_selector(ImpossibleSearchLayer::onSearchTheoretically)
        );
        theoBtn->setPosition({35.f, winSize.height - 105.f});
        searchMenu->addChild(theoBtn);

        return true;
    }

    void openCustomListSearch(const std::set<int>& idSet) {
        if (idSet.empty()) {
            FLAlertLayer::create("Пусто", "В этом списке пока нет уровней.", "OK")->show();
            return;
        }
        std::string idListStr;
        for (int id : idSet) {
            if (!idListStr.empty()) idListStr += ",";
            idListStr += std::to_string(id);
        }
        auto searchObj = GJSearchObject::create(SearchType::MapPackOnClick, idListStr);
        auto browser = LevelBrowserLayer::scene(searchObj);
        CCDirector::sharedDirector()->pushScene(CCTransitionFade::create(0.5f, browser));
    }

    void onSearchPhysically(CCObject*) {
        openCustomListSearch(g_physicallyIDs);
    }

    void onSearchTheoretically(CCObject*) {
        openCustomListSearch(g_theoreticallyIDs);
    }
};
