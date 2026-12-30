#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

using namespace geode::prelude;

enum class DiffTab { Core = 0, Demons = 1, GDDP = 2, Variants = 3, Extra = 4, Cosmic = 5 };

struct FaceEntry {
    DiffTab tab;
    std::string frameName;
    std::string labelText;
    std::string defaultStars;
};

static std::vector<FaceEntry> g_allFaces;

void buildFaceRegistry() {
    g_allFaces.clear();
    // 1. Core
    g_allFaces.push_back({ DiffTab::Core, "difficulty_00_btn_001.png", "NA", "0" });
    g_allFaces.push_back({ DiffTab::Core, "difficulty_auto_btn_001.png", "Auto", "1" });
    g_allFaces.push_back({ DiffTab::Core, "difficulty_01_btn_001.png", "Easy", "2" });
    g_allFaces.push_back({ DiffTab::Core, "difficulty_02_btn_001.png", "Normal", "3" });
    g_allFaces.push_back({ DiffTab::Core, "difficulty_03_btn_001.png", "Hard", "5" });
    g_allFaces.push_back({ DiffTab::Core, "difficulty_04_btn_001.png", "Harder", "7" });
    g_allFaces.push_back({ DiffTab::Core, "difficulty_05_btn_001.png", "Insane", "9" });

    // 2. Demons
    g_allFaces.push_back({ DiffTab::Demons, "difficulty_07_btn_001.png", "Easy Demon", "10" });
    g_allFaces.push_back({ DiffTab::Demons, "difficulty_08_btn_001.png", "Medium Demon", "10" });
    g_allFaces.push_back({ DiffTab::Demons, "difficulty_06_btn_001.png", "Hard Demon", "10" });
    g_allFaces.push_back({ DiffTab::Demons, "difficulty_09_btn_001.png", "Insane Demon", "10" });
    g_allFaces.push_back({ DiffTab::Demons, "difficulty_10_btn_001.png", "Extreme Demon", "10" });

    // 6. Cosmic (Seraphic & Uni-Cosmic)
    if (CCSpriteFrameCache::get()->spriteFrameByName("seraphic.png"_spr))
        g_allFaces.push_back({ DiffTab::Cosmic, "seraphic.png"_spr, "Seraphic", "999" });
    if (CCSpriteFrameCache::get()->spriteFrameByName("unicosmic.png"_spr))
        g_allFaces.push_back({ DiffTab::Cosmic, "unicosmic.png"_spr, "Uni-Cosmic", "10^10^10" });

    // Auto-scan installed external mods
    struct ModRule { std::string modID; DiffTab tab; std::string stars; };
    std::vector<ModRule> rules = {
        { "uproxide.more_difficulties", DiffTab::Core, "4" },
        { "hiimjustin000.demons_in_between", DiffTab::Demons, "10" },
        { "itzkiba.grandpa_demon", DiffTab::Demons, "10" },
        { "minemaker0430.gddp_integration", DiffTab::GDDP, "10" },
        { "adyagd.godlikefaces", DiffTab::Variants, "10" },
        { "ziegenhainy.shiny-hunting", DiffTab::Variants, "10" },
        { "olyb.horn", DiffTab::Variants, "7" },
        { "coolender32.etohdifficulties", DiffTab::Extra, "10" },
        { "arcticwoof.rated_layouts", DiffTab::Extra, "10" }
    };

    auto dict = CCSpriteFrameCache::get()->m_pSpriteFrames;
    if (!dict) return;

    for (auto [name, frame] : CCDictionaryExt<std::string, CCSpriteFrame*>(dict)) {
        if (name.find("small") != std::string::npos || name.find("icon") != std::string::npos) continue;
        if (frame && (frame->getOriginalSize().width > 110.f || frame->getOriginalSize().height > 110.f)) continue;
        for (const auto& r : rules) {
            if (Loader::get()->isModLoaded(r.modID) && name.rfind(r.modID + "/", 0) == 0) {
                g_allFaces.push_back({ r.tab, name, "Custom", r.stars });
                break;
            }
        }
    }
}
class UltimateFakeRatePopup : public geode::Popup {
protected:
    int m_levelID;
    std::function<void()> m_onApply;
    std::string m_selectedFrame = "difficulty_02_btn_001.png";
    std::string m_selectedLabel = "Normal";
    int m_featureState = 0;
    int m_currency = 0;
    int m_page = 0;
    DiffTab m_activeTab = DiffTab::Core;
    CCNode* m_gridContainer = nullptr;
    TextInput* m_starsInput = nullptr;

    bool init(int levelID, std::function<void()> onApply) {
        if (!Popup::init(400.f, 255.f)) return false;
        if (g_allFaces.empty()) buildFaceRegistry();

        m_levelID = levelID;
        m_onApply = onApply;
        this->setTitle("Ultimate Fake Rate");

        auto winSize = m_mainLayer->getContentSize();
        auto key = fmt::format("lvl_{}", levelID);
        std::string savedStars = "3";

        if (Mod::get()->hasSavedValue(key)) {
            auto obj = Mod::get()->getSavedValue<matjson::Value>(key);
            m_selectedFrame = obj["frame"].asString().unwrapOr("difficulty_02_btn_001.png");
            m_selectedLabel = obj["label"].asString().unwrapOr("Normal");
            savedStars = obj["stars"].asString().unwrapOr("3");
            m_featureState = obj["feature"].asInt().unwrapOr(0);
            m_currency = obj["currency"].asInt().unwrapOr(0);
        }

        const char* tabNames[] = { "Core", "Demons", "GDDP", "Variants", "Extra", "Cosmic" };
        auto tabMenu = CCMenu::create();
        tabMenu->setPosition({ winSize.width / 2, winSize.height - 46.f });
        tabMenu->setLayout(RowLayout::create()->setGap(4.f));

        for (int i = 0; i < 6; i++) {
            auto spr = ButtonSprite::create(tabNames[i], 42, true, "bigFont.fnt", "GJ_button_04.png", 20.f, 0.4f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(UltimateFakeRatePopup::onTabSelect));
            btn->setTag(i);
            tabMenu->addChild(btn);
        }
        tabMenu->updateLayout();
        m_mainLayer->addChild(tabMenu);

        auto arrowMenu = CCMenu::create();
        arrowMenu->setPosition({ 0.f, 0.f });

        auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        prevSpr->setScale(0.65f);
        auto prevBtn = CCMenuItemSpriteExtra::create(prevSpr, this, menu_selector(UltimateFakeRatePopup::onPrevPage));
        prevBtn->setPosition({ 18.f, winSize.height / 2 + 8.f });

        auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        nextSpr->setFlipX(true);
        nextSpr->setScale(0.65f);
        auto nextBtn = CCMenuItemSpriteExtra::create(nextSpr, this, menu_selector(UltimateFakeRatePopup::onNextPage));
        nextBtn->setPosition({ winSize.width - 18.f, winSize.height / 2 + 8.f });

        arrowMenu->addChild(prevBtn);
        arrowMenu->addChild(nextBtn);
        m_mainLayer->addChild(arrowMenu);

        m_gridContainer = CCNode::create();
        m_gridContainer->setPosition({ winSize.width / 2, winSize.height / 2 + 8.f });
        m_mainLayer->addChild(m_gridContainer);
        rebuildGrid();

        m_starsInput = TextInput::create(115.f, "Stars / Text");
        m_starsInput->setPosition({ winSize.width / 2, 54.f });
        m_starsInput->setString(savedStars);
        m_starsInput->setCommonFilter(CommonFilter::Any);
        m_mainLayer->addChild(m_starsInput);

        auto bottomMenu = CCMenu::create();
        bottomMenu->setPosition({ winSize.width / 2, 22.f });
        bottomMenu->setLayout(RowLayout::create()->setGap(8.f));

        bottomMenu->addChild(CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Feature", 52, true, "bigFont.fnt", "GJ_button_05.png", 24.f, 0.45f),
            this, menu_selector(UltimateFakeRatePopup::onCycleFeature)
        ));
        bottomMenu->addChild(CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Icon", 42, true, "bigFont.fnt", "GJ_button_05.png", 24.f, 0.45f),
            this, menu_selector(UltimateFakeRatePopup::onCycleCurrency)
        ));
        bottomMenu->addChild(CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Reset", 46, true, "bigFont.fnt", "GJ_button_06.png", 24.f, 0.45f),
            this, menu_selector(UltimateFakeRatePopup::onReset)
        ));
        bottomMenu->addChild(CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Apply", 52, true, "bigFont.fnt", "GJ_button_01.png", 24.f, 0.45f),
            this, menu_selector(UltimateFakeRatePopup::onSave)
        ));
        bottomMenu->updateLayout();
        m_mainLayer->addChild(bottomMenu);
        return true;
    }
    std::vector<int> getTabIndices() {
        std::vector<int> list;
        for (size_t i = 0; i < g_allFaces.size(); i++) {
            if (g_allFaces[i].tab == m_activeTab) list.push_back(static_cast<int>(i));
        }
        return list;
    }

    void rebuildGrid() {
        m_gridContainer->removeAllChildren();
        auto indices = getTabIndices();
        int perPage = 21;
        int maxPage = indices.empty() ? 0 : (static_cast<int>(indices.size()) - 1) / perPage;
        if (m_page > maxPage) m_page = 0;
        if (m_page < 0) m_page = maxPage;

        auto menu = CCMenu::create();
        menu->setContentSize({ 320.f, 115.f });
        menu->setPosition({ 0.f, 0.f });
        menu->setLayout(RowLayout::create()->setGrowCrossAxis(true)->setCrossAxisOverflow(false)->setGap(8.f));

        int start = m_page * perPage;
        int end = std::min(start + perPage, static_cast<int>(indices.size()));
        for (int idx = start; idx < end; idx++) {
            int faceIdx = indices[idx];
            auto spr = CCSprite::createWithSpriteFrameName(g_allFaces[faceIdx].frameName.c_str());
            if (!spr) continue;
            float maxDim = std::max(spr->getContentSize().width, spr->getContentSize().height);
            spr->setScale(maxDim > 0.f ? (30.f / maxDim) : 0.6f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(UltimateFakeRatePopup::onPickFace));
            btn->setTag(faceIdx);
            menu->addChild(btn);
        }
        menu->updateLayout();
        m_gridContainer->addChild(menu);
    }

    void onTabSelect(CCObject* sender) { m_activeTab = static_cast<DiffTab>(sender->getTag()); m_page = 0; rebuildGrid(); }
    void onPrevPage(CCObject*) { m_page--; rebuildGrid(); }
    void onNextPage(CCObject*) { m_page++; rebuildGrid(); }
    void onPickFace(CCObject* sender) {
        int idx = sender->getTag();
        if (idx >= 0 && idx < static_cast<int>(g_allFaces.size())) {
            m_selectedFrame = g_allFaces[idx].frameName;
            m_selectedLabel = g_allFaces[idx].labelText;
            m_starsInput->setString(g_allFaces[idx].defaultStars);
            Notification::create("Face Selected!", NotificationIcon::Success)->show();
        }
    }
    void onCycleFeature(CCObject*) {
        m_featureState = (m_featureState + 1) % 5;
        const char* names[] = { "None", "Featured", "Epic", "Legendary", "Mythic" };
        Notification::create(fmt::format("Feature: {}", names[m_featureState]), NotificationIcon::Info)->show();
    }
    void onCycleCurrency(CCObject*) {
        m_currency = (m_currency + 1) % 4;
        const char* names[] = { "Stars", "Moons", "Sparks", "Planets" };
        Notification::create(fmt::format("Icon: {}", names[m_currency]), NotificationIcon::Info)->show();
    }
    void onReset(CCObject*) {
        Mod::get()->setSavedValue(fmt::format("lvl_{}", m_levelID), matjson::Value());
        if (m_onApply) m_onApply();
        this->onClose(nullptr);
    }
    void onSave(CCObject*) {
        matjson::Value obj;
        obj["frame"] = m_selectedFrame;
        obj["label"] = m_selectedLabel;
        obj["stars"] = m_starsInput->getString();
        obj["feature"] = m_featureState;
        obj["currency"] = m_currency;
        Mod::get()->setSavedValue(fmt::format("lvl_{}", m_levelID), obj);
        if (m_onApply) m_onApply();
        this->onClose(nullptr);
    }
public:
    static UltimateFakeRatePopup* create(int levelID, std::function<void()> onApply) {
        auto ret = new UltimateFakeRatePopup();
        if (ret && ret->init(levelID, onApply)) { ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }
};

class $modify(MyLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;
        if (auto menu = this->getChildByID("left-side-menu")) {
            auto spr = CCSprite::createWithSpriteFrameName("GJ_starsIcon_001.png");
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(MyLevelInfoLayer::onOpenPopup));
            menu->addChild(btn);
            menu->updateLayout();
        }
        Loader::get()->queueInMainThread([this]() { this->applyFakeRate(); });
        return true;
    }

    void updateLabelValues() {
        LevelInfoLayer::updateLabelValues();
        Loader::get()->queueInMainThread([this]() { this->applyFakeRate(); });
    }

    void onOpenPopup(CCObject*) {
        UltimateFakeRatePopup::create(m_level->m_levelID.value(), [this]() {
            Loader::get()->queueInMainThread([this]() { this->applyFakeRate(); });
        })->show();
    }

    void applyFakeRate() {
        auto key = fmt::format("lvl_{}", m_level->m_levelID.value());
        if (!Mod::get()->hasSavedValue(key)) return;
        auto obj = Mod::get()->getSavedValue<matjson::Value>(key);
        auto frameName = obj["frame"].asString().unwrapOr("");
        if (frameName.empty()) return;

        if (m_difficultySprite) {
            if (auto frame = CCSpriteFrameCache::get()->spriteFrameByName(frameName.c_str())) {
                m_difficultySprite->setDisplayFrame(frame);
                float maxDim = std::max(frame->getOriginalSize().width, frame->getOriginalSize().height);
                if (maxDim > 70.f) m_difficultySprite->setScale(48.f / maxDim);
            }
            m_difficultySprite->updateFeatureState(static_cast<GJFeatureState>(obj["feature"].asInt().unwrapOr(0)));
        }
        auto labelText = obj["label"].asString().unwrapOr("");
        if (auto demonLabel = typeinfo_cast<CCLabelBMFont*>(this->getChildByID("demon-label")))
            demonLabel->setVisible(labelText.find("Demon") != std::string::npos);
        if (m_starsLabel) {
            m_starsLabel->setVisible(true);
            m_starsLabel->setString(obj["stars"].asString().unwrapOr("0").c_str());
        }
        if (m_starsIcon) {
            m_starsIcon->setVisible(true);
            int curr = obj["currency"].asInt().unwrapOr(0);
            const char* iconName = "GJ_starsIcon_001.png";
            if (curr == 1) iconName = "moon_01_001.png";
            else if (curr == 2 && Loader::get()->isModLoaded("arcticwoof.rated_layouts"))
                iconName = "arcticwoof.rated_layouts/sparkIcon.png";
            else if (curr == 3 && Loader::get()->isModLoaded("arcticwoof.rated_layouts"))
                iconName = "arcticwoof.rated_layouts/planetIcon.png";
            if (auto iconFrame = CCSpriteFrameCache::get()->spriteFrameByName(iconName))
                m_starsIcon->setDisplayFrame(iconFrame);
        }
    }
};
