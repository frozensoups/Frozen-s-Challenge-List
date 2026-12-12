#include <Geode/modify/CCLabelBMFont.hpp>
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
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
    async::spawn(web::WebRequest().get(url), [](web::WebResponse res) {
        if (res.ok()) {
            auto j = res.json();
            if (j.isOk()) parseLevelsJson(j.unwrap());
        }
    });
}

class DeergAdminPopup : public geode::Popup {
protected:
    GJGameLevel* m_level = nullptr;
    int m_rank = 1;
    int m_cp = 1;
    CCLabelBMFont* m_rankLabel = nullptr;
    CCLabelBMFont* m_cpLabel = nullptr;

    std::string getCpTitle(int cp) {
        static const char* names[] = {"", "Star Rate (1 CP)", "Featured (2 CP)", "Epic (3 CP)", "Legendary (4 CP)", "Mythic (5 CP)"};
        return (cp >= 1 && cp <= 5) ? names[cp] : "Star Rate (1 CP)";
    }

    void updateLabels() {
        if (m_rankLabel) m_rankLabel->setString(fmt::format("Rank (Placeholder): #{}", m_rank).c_str());
        if (m_cpLabel) m_cpLabel->setString(fmt::format("Rating: {}", getCpTitle(m_cp)).c_str());
    }

    CCMenuItemSpriteExtra* makeArrow(bool right, SEL_MenuHandler cb) {
        auto spr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        spr->setFlipX(right);
        spr->setScale(0.65f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, cb);
        btn->setPosition({right ? 135.f : -135.f, 0.f});
        return btn;
    }

    bool init(GJGameLevel* level) {
        if (!Popup::init(340.f, 220.f)) return false;
        m_level = level;
        this->setTitle("Deerg List - Admin Panel");

        std::string idStr = std::to_string(level->m_levelID.value());
        m_rank = g_listLevels.contains(idStr) ? g_listLevels[idStr] : static_cast<int>(g_listLevels.size()) + 1;

        auto win = m_mainLayer->getContentSize();
        auto info = CCLabelBMFont::create(fmt::format("{} (ID: {})", std::string(level->m_levelName), idStr).c_str(), "goldFont.fnt");
        info->setScale(0.55f);
        info->setPosition({win.width / 2.f, win.height - 52.f});
        m_mainLayer->addChild(info);

        m_rankLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_rankLabel->setScale(0.45f);
        m_rankLabel->setPosition({win.width / 2.f, win.height / 2.f + 22.f});
        m_mainLayer->addChild(m_rankLabel);

        auto rMenu = CCMenu::create();
        rMenu->setPosition({win.width / 2.f, win.height / 2.f + 22.f});
        rMenu->addChild(makeArrow(false, menu_selector(DeergAdminPopup::onRankDown)));
        rMenu->addChild(makeArrow(true, menu_selector(DeergAdminPopup::onRankUp)));
        m_mainLayer->addChild(rMenu);

        m_cpLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_cpLabel->setScale(0.45f);
        m_cpLabel->setPosition({win.width / 2.f, win.height / 2.f - 22.f});
        m_mainLayer->addChild(m_cpLabel);

        auto cMenu = CCMenu::create();
        cMenu->setPosition({win.width / 2.f, win.height / 2.f - 22.f});
        cMenu->addChild(makeArrow(false, menu_selector(DeergAdminPopup::onCpDown)));
        cMenu->addChild(makeArrow(true, menu_selector(DeergAdminPopup::onCpUp)));
        m_mainLayer->addChild(cMenu);

        auto btnSpr = ButtonSprite::create("Add to List", "goldFont.fnt", "GJ_button_01.png", 0.8f);
        auto btn = CCMenuItemSpriteExtra::create(btnSpr, this, menu_selector(DeergAdminPopup::onSubmit));
        auto bMenu = CCMenu::createWithItem(btn);
        bMenu->setPosition({win.width / 2.f, 34.f});
        m_mainLayer->addChild(bMenu);

        updateLabels();
        return true;
    }

    void onRankDown(CCObject*) { if (m_rank > 1) m_rank--; updateLabels(); }
    void onRankUp(CCObject*) { m_rank++; updateLabels(); }
    void onCpDown(CCObject*) { if (m_cp > 1) m_cp--; updateLabels(); }
    void onCpUp(CCObject*) { if (m_cp < 5) m_cp++; updateLabels(); }

    void onSubmit(CCObject*) {
        std::string secret = Mod::get()->getSettingValue<std::string>("admin-secret");
        auto url = Mod::get()->getSettingValue<std::string>("api-url") + "/api/admin/add_level";
        std::string creator = std::string(m_level->m_creatorName);
        if (creator.empty()) creator = "Unknown";

        matjson::Value body = matjson::makeObject({
            {"level_id", std::to_string(m_level->m_levelID.value())},
            {"name", std::string(m_level->m_levelName)},
            {"creator", creator},
            {"rank", m_rank},
            {"creator_points", m_cp}
        });

        auto req = web::WebRequest();
        req.header("X-Admin-Secret", secret);
        req.bodyJSON(body);
        async::spawn(req.post(url), [](web::WebResponse res) {
            if (res.ok()) {
                auto j = res.json();
                if (j.isOk() && j.unwrap().contains("levels")) parseLevelsJson(j.unwrap()["levels"]);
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
        if (ret && ret->init(level)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(ListLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;
        std::string idStr = std::to_string(level->m_levelID.value());
        if (g_listLevels.contains(idStr)) {
            auto label = CCLabelBMFont::create(fmt::format("Deerg List: #{}", g_listLevels[idStr]).c_str(), "goldFont.fnt");
            label->setScale(0.55f);
            auto win = CCDirector::sharedDirector()->getWinSize();
            label->setPosition({win.width / 2.f, win.height - 52.f});
            this->addChild(label);
        }
        if (!Mod::get()->getSettingValue<std::string>("admin-secret").empty()) {
            if (auto leftMenu = this->getChildByID("left-side-menu")) {
                auto spr = CircleButtonSprite::createWithSpriteFrameName("GJ_starsIcon_001.png", 1.f, CircleBaseColor::Green, CircleBaseSize::Medium);
                auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ListLevelInfoLayer::onOpenAdmin));
                btn->setID("deerg-admin-btn");
                leftMenu->addChild(btn);
                leftMenu->updateLayout();
            }
        }
        return true;
    }
    void onOpenAdmin(CCObject*) {
        if (auto popup = DeergAdminPopup::create(m_level)) popup->show();
    }
};

class $modify(ListPlayLayer, PlayLayer) {
    void levelComplete() {
        PlayLayer::levelComplete();
        if (!Mod::get()->getSettingValue<bool>("auto-submit") || m_isPracticeMode || m_isTestMode) return;
        std::string idStr = std::to_string(m_level->m_levelID.value());
        if (!g_listLevels.contains(idStr)) return;

        std::string apiKey = Mod::get()->getSettingValue<std::string>("api-key");
        if (apiKey.empty()) {
            Notification::create("Set your API key from !reg in mod settings!", NotificationIcon::Warning)->show();
            return;
        }
        auto url = Mod::get()->getSettingValue<std::string>("api-url") + "/api/submit";
        matjson::Value body = matjson::makeObject({{"level_id", idStr}, {"percent", 100}, {"attempts", m_attempts}});

        auto req = web::WebRequest();
        req.header("X-API-Key", apiKey);
        req.bodyJSON(body);
        async::spawn(req.post(url), [](web::WebResponse res) {
            if (res.ok()) Notification::create("Record submitted to Deerg List!", NotificationIcon::Success)->show();
            else Notification::create("Failed to submit record to Deerg List!", NotificationIcon::Error)->show();
            class $modify(SlantedTextHook, cocos2d::CCLabelBMFont) {
    bool initWithString(const char* str, const char* fntFile, float width, cocos2d::CCTextAlignment alignment, cocos2d::CCPoint imageOffset) {
        if (!cocos2d::CCLabelBMFont::initWithString(str, fntFile, width, alignment, imageOffset)) return false;
        this->setSkewX(14.f);
        return true;
    }
};

        });
    }
};
