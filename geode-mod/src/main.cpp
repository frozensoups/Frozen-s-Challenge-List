#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/utils/web.hpp>
#include <matjson.hpp>

using namespace geode::prelude;

static std::unordered_map<std::string, int> g_listLevels;

void parseLevelsJson(matjson::Value const& obj) {
    g_listLevels.clear();
    for (auto& [key, val] : obj) {
        if (val.contains("rank") && val["rank"].isNumber()) {
            g_listLevels[key] = static_cast<int>(val["rank"].asInt().unwrapOr(0));
        }
    }
}

$execute {
    auto url = Mod::get()->getSettingValue<std::string>("api-url") + "/api/list";
    web::WebRequest req;
    req.get(url).listen([](web::WebResponse* res) {
        if (res->ok()) {
            auto jsonRes = res->json();
            if (jsonRes.isOk()) {
                parseLevelsJson(jsonRes.unwrap());
            }
        }
    });
}

// === IN-GAME ADMIN POPUP ===
class DeergAdminPopup : public geode::Popup<GJGameLevel*> {
protected:
    GJGameLevel* m_level = nullptr;
    int m_rank = 1;
    int m_cp = 1; // 1 = Star Rate .. 5 = Mythic

    CCLabelBMFont* m_rankLabel = nullptr;
    CCLabelBMFont* m_cpLabel = nullptr;

    std::string getCpTitle(int cp) {
        switch (cp) {
            case 1: return "Star Rate (1 CP)";
            case 2: return "Featured (2 CP)";
            case 3: return "Epic (3 CP)";
            case 4: return "Legendary (4 CP)";
            case 5: return "Mythic (5 CP)";
            default: return "Star Rate (1 CP)";
        }
    }

    void updateLabels() {
        if (m_rankLabel) {
            m_rankLabel->setString(fmt::format("Rank (Placeholder): #{}", m_rank).c_str());
        }
        if (m_cpLabel) {
            m_cpLabel->setString(fmt::format("Rating: {}", getCpTitle(m_cp)).c_str());
        }
    }

    bool setup(GJGameLevel* level) override {
        m_level = level;
        this->setTitle("Deerg List - Admin Panel");

        std::string idStr = std::to_string(level->m_levelID.value());
        if (g_listLevels.contains(idStr)) {
            m_rank = g_listLevels[idStr];
        } else {
            m_rank = static_cast<int>(g_listLevels.size()) + 1;
        }

        auto winSize = m_mainLayer->getContentSize();

        auto infoLabel = CCLabelBMFont::create(
            fmt::format("{} (ID: {})", std::string(level->m_levelName), idStr).c_str(),
            "goldFont.fnt"
        );
        infoLabel->setScale(0.55f);
        infoLabel->setPosition({winSize.width / 2.f, winSize.height - 52.f});
        m_mainLayer->addChild(infoLabel);

        // --- Rank selector ---
        m_rankLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_rankLabel->setScale(0.45f);
        m_rankLabel->setPosition({winSize.width / 2.f, winSize.height / 2.f + 22.f});
        m_mainLayer->addChild(m_rankLabel);

        auto rankMenu = CCMenu::create();
        rankMenu->setPosition({winSize.width / 2.f, winSize.height / 2.f + 22.f});
        m_mainLayer->addChild(rankMenu);

        auto leftRankSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        leftRankSpr->setScale(0.65f);
        auto leftRankBtn = CCMenuItemSpriteExtra::create(leftRankSpr, this, menu_selector(DeergAdminPopup::onRankDown));
        leftRankBtn->setPosition({-135.f, 0.f});
        rankMenu->addChild(leftRankBtn);

        auto rightRankSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        rightRankSpr->setFlipX(true);
        rightRankSpr->setScale(0.65f);
        auto rightRankBtn = CCMenuItemSpriteExtra::create(rightRankSpr, this, menu_selector(DeergAdminPopup::onRankUp));
        rightRankBtn->setPosition({135.f, 0.f});
        rankMenu->addChild(rightRankBtn);

        // --- Rating selector (1..5 CP) ---
        m_cpLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_cpLabel->setScale(0.45f);
        m_cpLabel->setPosition({winSize.width / 2.f, winSize.height / 2.f - 22.f});
        m_mainLayer->addChild(m_cpLabel);

        auto cpMenu = CCMenu::create();
        cpMenu->setPosition({winSize.width / 2.f, winSize.height / 2.f - 22.f});
        m_mainLayer->addChild(cpMenu);

        auto leftCpSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        leftCpSpr->setScale(0.65f);
        auto leftCpBtn = CCMenuItemSpriteExtra::create(leftCpSpr, this, menu_selector(DeergAdminPopup::onCpDown));
        leftCpBtn->setPosition({-135.f, 0.f});
        cpMenu->addChild(leftCpBtn);

        auto rightCpSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        rightCpSpr->setFlipX(true);
        rightCpSpr->setScale(0.65f);
        auto rightCpBtn = CCMenuItemSpriteExtra::create(rightCpSpr, this, menu_selector(DeergAdminPopup::onCpUp));
        rightCpBtn->setPosition({135.f, 0.f});
        cpMenu->addChild(rightCpBtn);

        // --- Submit button ---
        auto submitSpr = ButtonSprite::create("Add to List", "goldFont.fnt", "GJ_button_01.png", 0.8f);
        auto submitBtn = CCMenuItemSpriteExtra::create(submitSpr, this, menu_selector(DeergAdminPopup::onSubmit));
        auto bottomMenu = CCMenu::createWithItem(submitBtn);
        bottomMenu->setPosition({winSize.width / 2.f, 34.f});
        m_mainLayer->addChild(bottomMenu);

        updateLabels();
        return true;
    }

    void onRankDown(CCObject*) {
        if (m_rank > 1) m_rank--;
        updateLabels();
    }

    void onRankUp(CCObject*) {
        m_rank++;
        updateLabels();
    }

    void onCpDown(CCObject*) {
        if (m_cp > 1) m_cp--;
        updateLabels();
    }

    void onCpUp(CCObject*) {
        if (m_cp < 5) m_cp++;
        updateLabels();
    }

    void onSubmit(CCObject*) {
        std::string secret = Mod::get()->getSettingValue<std::string>("admin-secret");
        auto url = Mod::get()->getSettingValue<std::string>("api-url") + "/api/admin/add_level";

        std::string idStr = std::to_string(m_level->m_levelID.value());
        std::string lvlName = std::string(m_level->m_levelName);
        std::string creatorName = std::string(m_level->m_creatorName);
        if (creatorName.empty()) creatorName = "Unknown";

        matjson::Value body = matjson::makeObject({
            {"level_id", idStr},
            {"name", lvlName},
            {"creator", creatorName},
            {"rank", m_rank},
            {"creator_points", m_cp}
        });

        web::WebRequest req;
        req.header("X-Admin-Secret", secret);
        req.bodyJSON(body);
        req.post(url).listen([](web::WebResponse* res) {
            if (res->ok()) {
                auto jsonRes = res->json();
                if (jsonRes.isOk()) {
                    auto data = jsonRes.unwrap();
                    if (data.contains("levels")) {
                        parseLevelsJson(data["levels"]);
                    }
                }
                Notification::create("Level added to Deerg List!", NotificationIcon::Success)->show();
            } else {
                Notification::create("Error: invalid admin password or server offline!", NotificationIcon::Error)->show();
            }
        });

        this->onClose(nullptr);
    }

public:
    static DeergAdminPopup* create(GJGameLevel* level) {
        auto ret = new DeergAdminPopup();
        if (ret && ret->initAnchored(340.f, 220.f, level)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// === LEVEL INFO PAGE ===
class $modify(ListLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        std::string idStr = std::to_string(level->m_levelID.value());
        if (g_listLevels.contains(idStr)) {
            int rank = g_listLevels[idStr];
            auto label = CCLabelBMFont::create(
                fmt::format("Deerg List: #{}", rank).c_str(),
                "goldFont.fnt"
            );
            label->setScale(0.55f);
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            label->setPosition({winSize.width / 2.f, winSize.height - 52.f});
            this->addChild(label);
        }

        std::string adminSecret = Mod::get()->getSettingValue<std::string>("admin-secret");
        if (!adminSecret.empty()) {
            if (auto leftMenu = this->getChildByID("left-side-menu")) {
                auto spr = CircleButtonSprite::createWithSpriteFrameName(
                    "GJ_starsIcon_001.png", 1.f, CircleBaseColor::Green, CircleBaseSize::Medium
                );
                auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ListLevelInfoLayer::onOpenAdmin));
                btn->setID("deerg-admin-btn");
                leftMenu->addChild(btn);
                leftMenu->updateLayout();
            }
        }

        return true;
    }

    void onOpenAdmin(CCObject*) {
        DeergAdminPopup::create(m_level)->show();
    }
};

// === AUTO-SUBMIT COMPLETION ===
class $modify(ListPlayLayer, PlayLayer) {
    void levelComplete() {
        PlayLayer::levelComplete();

        if (!Mod::get()->getSettingValue<bool>("auto-submit")) return;
        if (m_isPracticeMode || m_isTestMode) return;

        std::string idStr = std::to_string(m_level->m_levelID.value());
        if (!g_listLevels.contains(idStr)) return;

        std::string apiKey = Mod::get()->getSettingValue<std::string>("api-key");
        if (apiKey.empty()) {
            Notification::create("Set your API key from !reg in mod settings!", NotificationIcon::Warning)->show();
            return;
        }

        auto url = Mod::get()->getSettingValue<std::string>("api-url") + "/api/submit";
        matjson::Value body = matjson::makeObject({
            {"level_id", idStr},
            {"percent", 100},
            {"attempts", m_attempts}
        });

