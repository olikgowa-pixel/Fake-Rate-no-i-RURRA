#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

using namespace geode::prelude;

struct FaceEntry {
    std::string modID;      // Empty "" = vanilla GD sprite
    std::string frameName;  // Sprite frame or file name
    std::string labelText;
    std::string defaultStars;
};

static std::vector<FaceEntry> g_faces = {
    { "", "difficulty_00_btn_001.png", "NA", "0" },
    { "", "difficulty_auto_btn_001.png", "Auto", "1" },
    { "haucznik.heavenly-difficulty", "haucznik.heavenly-difficulty/heavenly.png", "Heavenly", "1.5" },
    { "", "difficulty_01_btn_001.png", "Easy", "2" },
    { "", "difficulty_02_btn_001.png", "Normal", "3" },
    { "", "difficulty_03_btn_001.png", "Hard", "5" },
    { "", "difficulty_04_btn_001.png", "Harder", "7" },
    { "", "difficulty_05_btn_001.png", "Insane", "9" },
    { "", "difficulty_07_btn_001.png", "Easy Demon", "10" },
    { "", "difficulty_08_btn_001.png", "Medium Demon", "10" },
    { "", "difficulty_06_btn_001.png", "Hard Demon", "10" },
    { "", "difficulty_09_btn_001.png", "Insane Demon", "10" },
    { "", "difficulty_10_btn_001.png", "Extreme Demon", "10" }
};

CCSprite* createFaceSprite(const std::string& name) {
    if (auto frame = CCSpriteFrameCache::get()->spriteFrameByName(name.c_str())) {
        return CCSprite::createWithSpriteFrame(frame);
    }
    if (auto spr = CCSprite::create(name.c_str())) {
        if (spr->getContentSize().width > 0) {
            return spr;
        }
    }
    return nullptr;
}

bool isFaceAvailable(const FaceEntry& entry) {
    if (!entry.modID.empty() && !Loader::get()->isModLoaded(entry.modID)) {
        return false;
    }
    return createFaceSprite(entry.frameName) != nullptr;
}

class SimpleFakeRatePopup : public geode::Popup {
protected:
    int m_levelID;
    std::function<void()> m_onApply;
    std::string m_selectedFrame = "difficulty_02_btn_001.png";
    std::string m_selectedLabel = "Normal";
    int m_featureState = 0;
    TextInput* m_starsInput = nullptr;

    bool init(int levelID, std::function<void()> onApply) {
        if (!Popup::init(360.f, 240.f)) return false;

        m_levelID = levelID;
        m_onApply = onApply;
        this->setTitle("Simple Fake Rate");

        auto winSize = m_mainLayer->getContentSize();
        auto key = fmt::format("lvl_{}", levelID);

        std::string savedStars = "3";
        if (Mod::get()->hasSavedValue(key)) {
            auto obj = Mod::get()->getSavedValue<matjson::Value>(key);
            m_selectedFrame = obj["frame"].asString().unwrapOr("difficulty_02_btn_001.png");
            m_selectedLabel = obj["label"].asString().unwrapOr("Normal");
            savedStars = obj["stars"].asString().unwrapOr("3");
            m_featureState = obj["feature"].asInt().unwrapOr(0);
        }

        // Grid of Faces (Vanilla + Heavenly!)
        auto gridMenu = CCMenu::create();
        gridMenu->setContentSize({ 320.f, 110.f });
        gridMenu->setPosition({ winSize.width / 2, winSize.height / 2 + 20.f });
        gridMenu->setLayout(
            RowLayout::create()
                ->setGrowCrossAxis(true)
                ->setCrossAxisOverflow(false)
                ->setGap(10.f)
        );

        for (size_t i = 0; i < g_faces.size(); i++) {
            if (!isFaceAvailable(g_faces[i])) continue;

            auto spr = createFaceSprite(g_faces[i].frameName);
            if (!spr) continue;
            spr->setScale(0.68f);

            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(SimpleFakeRatePopup::onPickFace));
            btn->setTag(static_cast<int>(i));
            gridMenu->addChild(btn);
        }
        gridMenu->updateLayout();
        m_mainLayer->addChild(gridMenu);

        // Star Input Box (supports 1.5, RURA, 999, 10^10^10!)
        m_starsInput = TextInput::create(100.f, "Stars");
        m_starsInput->setPosition({ winSize.width / 2, 58.f });
        m_starsInput->setString(savedStars);
        m_starsInput->setCommonFilter(CommonFilter::Any);
        m_mainLayer->addChild(m_starsInput);

        // Bottom Buttons: Feature, Reset, Apply
        auto bottomMenu = CCMenu::create();
        bottomMenu->setPosition({ winSize.width / 2, 24.f });
        bottomMenu->setLayout(RowLayout::create()->setGap(10.f));

        auto featBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Feature", 55, true, "bigFont.fnt", "GJ_button_05.png", 24.f, 0.5f),
            this, menu_selector(SimpleFakeRatePopup::onCycleFeature)
        );
        auto resetBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Reset", 50, true, "bigFont.fnt", "GJ_button_06.png", 24.f, 0.5f),
            this, menu_selector(SimpleFakeRatePopup::onReset)
        );
        auto applyBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Apply", 55, true, "bigFont.fnt", "GJ_button_01.png", 24.f, 0.5f),
            this, menu_selector(SimpleFakeRatePopup::onSave)
        );

        bottomMenu->addChild(featBtn);
        bottomMenu->addChild(resetBtn);
        bottomMenu->addChild(applyBtn);
        bottomMenu->updateLayout();
        m_mainLayer->addChild(bottomMenu);

        return true;
    }

    void onPickFace(CCObject* sender) {
        int idx = sender->getTag();
        m_selectedFrame = g_faces[idx].frameName;
        m_selectedLabel = g_faces[idx].labelText;
        m_starsInput->setString(g_faces[idx].defaultStars);
    }

    void onCycleFeature(CCObject*) {
        m_featureState = (m_featureState + 1) % 5;
        const char* names[] = { "None", "Featured", "Epic", "Legendary", "Mythic" };
        Notification::create(fmt::format("Feature: {}", names[m_featureState]), NotificationIcon::Info)->show();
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
        Mod::get()->setSavedValue(fmt::format("lvl_{}", m_levelID), obj);
        if (m_onApply) m_onApply();
        this->onClose(nullptr);
    }

public:
    static SimpleFakeRatePopup* create(int levelID, std::function<void()> onApply) {
        auto ret = new SimpleFakeRatePopup();
        if (ret && ret->init(levelID, onApply)) {
            ret->autorelease();
            return ret;
        }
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

        applyFakeRate();
        return true;
    }

    void onOpenPopup(CCObject*) {
        SimpleFakeRatePopup::create(m_level->m_levelID, [this]() {
            this->applyFakeRate();
        })->show();
    }

    void applyFakeRate() {
        auto key = fmt::format("lvl_{}", m_level->m_levelID);
        if (!Mod::get()->hasSavedValue(key)) return;

        auto obj = Mod::get()->getSavedValue<matjson::Value>(key);
        auto frameName = obj["frame"].asString().unwrapOr("");
        if (frameName.empty()) return;

        if (m_difficultySprite) {
            if (auto newSpr = createFaceSprite(frameName)) {
                m_difficultySprite->setDisplayFrame(newSpr->displayFrame());
            }
            int feat = obj["feature"].asInt().unwrapOr(0);
            m_difficultySprite->updateFeatureState(static_cast<GJFeatureState>(feat));
        }

        // Hide "DEMON" text if we switched to a non-demon face like Heavenly!
        auto labelText = obj["label"].asString().unwrapOr("");
        if (auto demonLabel = typeinfo_cast<CCLabelBMFont*>(this->getChildByID("demon-label"))) {
            bool isDemon = labelText.find("Demon") != std::string::npos;
            demonLabel->setVisible(isDemon);
        }

        if (m_starsLabel) {
            m_starsLabel->setVisible(true);
            m_starsLabel->setString(obj["stars"].asString().unwrapOr("0").c_str());
        }

        if (m_starsIcon) {
            m_starsIcon->setVisible(true);
        }
    }
};
