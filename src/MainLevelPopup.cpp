#include "MainLevelPopup.hpp"

using namespace geode::prelude;

class DemonSubPopup : public Popup {
protected:
    MainLevelPopup* m_parentPopup = nullptr;
    int m_currentDemonDiff = 3;

    bool init(MainLevelPopup* parent, int currentDemonDiff) {
        m_parentPopup = parent;
        m_currentDemonDiff = currentDemonDiff;
        if (!Popup::init(330.f, 175.f)) return false;

        this->setTitle("Demon Filter");

        auto menu = CCMenu::create();
        menu->setPosition({ m_size.width / 2.f, m_size.height / 2.f + 5.f });
        m_mainLayer->addChild(menu);

        struct DemonOpt { int id; const char* name; };
        std::vector<DemonOpt> opts = {
            { 3, "EASY" },
            { 4, "MEDIUM" },
            { 0, "HARD" },
            { 5, "INSANE" },
            { 6, "EXTREME" }
        };

        const char* frames[5] = {
            "difficulty_07_btn_001.png",
            "difficulty_08_btn_001.png",
            "difficulty_06_btn_001.png",
            "difficulty_09_btn_001.png",
            "difficulty_10_btn_001.png"
        };

        float startX = -120.f;
        for (int i = 0; i < 5; ++i) {
            auto spr = CCSprite::createWithSpriteFrameName(frames[i]);
            if (!spr) spr = CCSprite::createWithSpriteFrameName("difficulty_06_btn_001.png");
            spr->setScale(0.75f);
            if (opts[i].id != m_currentDemonDiff) {
                spr->setColor({ 120, 120, 120 });
            }

            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(DemonSubPopup::onPick));
            btn->setTag(opts[i].id);
            btn->setPosition({ startX + i * 60.f, 0.f });
            menu->addChild(btn);

            auto lbl = CCLabelBMFont::create(opts[i].name, "bigFont.fnt");
            lbl->setScale(0.28f);
            lbl->setPosition({ startX + i * 60.f, -26.f });
            menu->addChild(lbl);
        }

        auto okSpr = ButtonSprite::create("OK", "goldFont.fnt", "GJ_button_01.png", 0.8f);
        auto okBtn = CCMenuItemSpriteExtra::create(okSpr, this, menu_selector(DemonSubPopup::onClose));
        okBtn->setPosition({ 0.f, -62.f });
        menu->addChild(okBtn);

        return true;
    }

    void onPick(CCObject* sender) {
        if (m_parentPopup) {
            m_parentPopup->setDemonDifficulty(sender->getTag());
        }
        this->onClose(nullptr);
    }

public:
    static DemonSubPopup* create(MainLevelPopup* parent, int currentDemonDiff) {
        auto ret = new DemonSubPopup();
        if (ret && ret->init(parent, currentDemonDiff)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

MainLevelPopup* MainLevelPopup::create(int levelID) {
    auto ret = new MainLevelPopup();
    if (ret && ret->init(levelID)) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool MainLevelPopup::init(int levelID) {
    m_levelID = levelID;
    if (!Popup::init(420.f, 290.f)) return false;

    auto baseLevel = LevelTools::getLevel(levelID, true);
    auto ov = MainLevelManager::get().getOverride(levelID);

    std::string currentName = (ov && ov->hasName) ? ov->levelName : (baseLevel ? std::string(baseLevel->m_levelName) : "Main Level");
    std::string currentDesc = (ov && ov->hasDesc) ? ov->levelDesc : "";

    if (ov && ov->hasDifficulty) {
        m_selectedDiff = ov->difficulty;
        m_selectedDemonDiff = ov->demonDifficulty;
    } else if (baseLevel) {
        if (baseLevel->m_autoLevel) m_selectedDiff = 7;
        else if (baseLevel->m_demon > 0) { m_selectedDiff = 6; m_selectedDemonDiff = baseLevel->m_demonDifficulty; }
        else m_selectedDiff = (int)baseLevel->m_difficulty;
    }

    if (ov && ov->hasSong) {
        m_audioTrack = ov->audioTrack;
        m_songID = ov->songID;
        m_isCustomSong = (m_songID > 0);
    } else if (baseLevel) {
        m_audioTrack = baseLevel->m_audioTrack;
        m_songID = baseLevel->m_songID;
        m_isCustomSong = (m_songID > 0);
    }

    if (ov && ov->hasBgColor) {
        m_hasCustomBg = true;
        m_bgColor = ov->bgColor;
    }

    float cx = m_size.width / 2.f;

    auto titleHeader = CCLabelBMFont::create("Level Name", "goldFont.fnt");
    titleHeader->setScale(0.55f);
    titleHeader->setPosition({ cx, m_size.height - 22.f });
    m_mainLayer->addChild(titleHeader);

    m_nameInput = TextInput::create(260.f, "Enter level name...", "bigFont.fnt");
    m_nameInput->setString(currentName);
    m_nameInput->setMaxCharCount(32);
    m_nameInput->setPosition({ cx, m_size.height - 46.f });
    m_mainLayer->addChild(m_nameInput);

    auto descHeader = CCLabelBMFont::create("Level Description", "goldFont.fnt");
    descHeader->setScale(0.45f);
    descHeader->setPosition({ cx, m_size.height - 70.f });
    m_mainLayer->addChild(descHeader);

    m_descInput = TextInput::create(340.f, "Enter description...", "chatFont.fnt");
    m_descInput->setString(currentDesc);
    m_descInput->setMaxCharCount(140);
    m_descInput->setPosition({ cx, m_size.height - 92.f });
    m_mainLayer->addChild(m_descInput);

    auto diffBg = CCScale9Sprite::create("square02b_001.png");
    diffBg->setColor({ 0, 0, 0 });
    diffBg->setOpacity(90);
    diffBg->setContentSize({ 360.f, 44.f });
    diffBg->setPosition({ cx, m_size.height - 130.f });
    m_mainLayer->addChild(diffBg);

    auto diffMenu = CCMenu::create();
    diffMenu->setPosition({ cx, m_size.height - 130.f });
    m_mainLayer->addChild(diffMenu);

    const char* diffFrames[8] = {
        "difficulty_00_btn_001.png",
        "difficulty_01_btn_001.png",
        "difficulty_02_btn_001.png",
        "difficulty_03_btn_001.png",
        "difficulty_04_btn_001.png",
        "difficulty_05_btn_001.png",
        "difficulty_06_btn_001.png",
        "difficulty_auto_btn_001.png"
    };

    m_diffButtons.clear();
    for (int i = 0; i < 8; ++i) {
        auto spr = CCSprite::createWithSpriteFrameName(diffFrames[i]);
        spr->setScale(0.68f);
        if (i == 6) m_demonFaceSprite = spr;

        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(MainLevelPopup::onSelectDiff));
        btn->setTag(i);
        btn->setPosition({ -150.f + i * 43.f, 0.f });
        diffMenu->addChild(btn);
        m_diffButtons.push_back(btn);
    }
    refreshDifficultyUI();

    auto songLabel = CCLabelBMFont::create("SELECT SONG:", "goldFont.fnt");
    songLabel->setScale(0.45f);
    songLabel->setPosition({ cx - 105.f, m_size.height - 166.f });
    m_mainLayer->addChild(songLabel);

    auto songTabMenu = CCMenu::create();
    songTabMenu->setPosition({ cx + 45.f, m_size.height - 166.f });
    m_mainLayer->addChild(songTabMenu);

    auto normSpr = ButtonSprite::create("Normal", 60, true, "bigFont.fnt", "GJ_button_01.png", 22.f, 0.45f);
    m_normalSongTab = CCMenuItemSpriteExtra::create(normSpr, this, menu_selector(MainLevelPopup::onSongModeNormal));
    m_normalSongTab->setPosition({ -36.f, 0.f });
    songTabMenu->addChild(m_normalSongTab);

    auto custSpr = ButtonSprite::create("Custom", 60, true, "bigFont.fnt", "GJ_button_04.png", 22.f, 0.45f);
    m_customSongTab = CCMenuItemSpriteExtra::create(custSpr, this, menu_selector(MainLevelPopup::onSongModeCustom));
    m_customSongTab->setPosition({ 36.f, 0.f });
    songTabMenu->addChild(m_customSongTab);

    m_normalSongNode = CCNode::create();
    m_normalSongNode->setPosition({ cx, m_size.height - 196.f });
    m_mainLayer->addChild(m_normalSongNode);

    auto normBox = CCScale9Sprite::create("square02b_001.png");
    normBox->setColor({ 80, 40, 15 });
    normBox->setContentSize({ 240.f, 30.f });
    m_normalSongNode->addChild(normBox);

    m_normalSongLabel = CCLabelBMFont::create("", "bigFont.fnt");
    m_normalSongLabel->setScale(0.42f);
    m_normalSongNode->addChild(m_normalSongLabel);

    auto arrowMenu = CCMenu::create();
    arrowMenu->setPosition({ 0.f, 0.f });
    m_normalSongNode->addChild(arrowMenu);

    auto leftSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    leftSpr->setScale(0.55f);
    auto leftBtn = CCMenuItemSpriteExtra::create(leftSpr, this, menu_selector(MainLevelPopup::onPrevTrack));
    leftBtn->setPosition({ -138.f, 0.f });
    arrowMenu->addChild(leftBtn);

    auto rightSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    rightSpr->setScale(0.55f);
    rightSpr->setFlipX(true);
    auto rightBtn = CCMenuItemSpriteExtra::create(rightSpr, this, menu_selector(MainLevelPopup::onNextTrack));
    rightBtn->setPosition({ 138.f, 0.f });
    arrowMenu->addChild(rightBtn);

    m_customSongNode = CCNode::create();
    m_customSongNode->setPosition({ cx, m_size.height - 196.f });
    m_mainLayer->addChild(m_customSongNode);

    m_customSongInput = TextInput::create(110.f, "Song ID...", "bigFont.fnt");
    m_customSongInput->setCommonFilter(CommonFilter::Uint);
    if (m_songID > 0) m_customSongInput->setString(std::to_string(m_songID));
    m_customSongInput->setPosition({ -125.f, 0.f });
    m_customSongInput->setCallback([this](const std::string& text) {
        m_songID = numFromString<int>(text).unwrapOr(0);
        rebuildCustomSongWidget();
    });
    m_customSongNode->addChild(m_customSongInput);

    refreshNormalSongLabel();
    rebuildCustomSongWidget();
    refreshSongModeUI();

    auto bottomMenu = CCMenu::create();
    bottomMenu->setPosition({ cx, 28.f });
    m_mainLayer->addChild(bottomMenu);
    m_colorSwatch = CCSprite::createWithSpriteFrameName("GJ_colorBtn_001.png");
    m_colorSwatch->setScale(0.75f);
    m_colorSwatch->setColor(m_bgColor);
    auto colorBtn = CCMenuItemSpriteExtra::create(m_colorSwatch, this, menu_selector(MainLevelPopup::onPickColor));
    colorBtn->setPosition({ -145.f, 0.f });
    bottomMenu->addChild(colorBtn);

    auto defSpr = ButtonSprite::create("Default", "goldFont.fnt", "GJ_button_04.png", 0.65f);
    auto defBtn = CCMenuItemSpriteExtra::create(defSpr, this, menu_selector(MainLevelPopup::onDefaultColor));
    defBtn->setPosition({ -75.f, 0.f });
    bottomMenu->addChild(defBtn);

    auto applySpr = ButtonSprite::create("Apply", "goldFont.fnt", "GJ_button_01.png", 0.85f);
    auto applyBtn = CCMenuItemSpriteExtra::create(applySpr, this, menu_selector(MainLevelPopup::onApply));
    applyBtn->setPosition({ 95.f, 0.f });
    bottomMenu->addChild(applyBtn);

    return true;
}

void MainLevelPopup::refreshDifficultyUI() {
    for (int i = 0; i < (int)m_diffButtons.size(); ++i) {
        auto spr = static_cast<CCSprite*>(m_diffButtons[i]->getNormalImage());
        if (i == m_selectedDiff) {
            spr->setColor({ 255, 255, 255 });
            spr->setScale(0.76f);
        } else {
            spr->setColor({ 110, 110, 110 });
            spr->setScale(0.65f);
        }
    }

    if (m_demonFaceSprite) {
        const char* frame = "difficulty_06_btn_001.png";
        switch (m_selectedDemonDiff) {
            case 3: frame = "difficulty_07_btn_001.png"; break;
            case 4: frame = "difficulty_08_btn_001.png"; break;
            case 5: frame = "difficulty_09_btn_001.png"; break;
            case 6: frame = "difficulty_10_btn_001.png"; break;
            default: frame = "difficulty_06_btn_001.png"; break;
        }
        if (auto newFrame = CCSpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName(frame)) {
            m_demonFaceSprite->setDisplayFrame(newFrame);
        }
    }
}

void MainLevelPopup::onSelectDiff(CCObject* sender) {
    int idx = sender->getTag();
    m_selectedDiff = idx;
    refreshDifficultyUI();
    if (idx == 6) {
        openDemonSubPopup();
    }
}

void MainLevelPopup::openDemonSubPopup() {
    DemonSubPopup::create(this, m_selectedDemonDiff)->show();
}

void MainLevelPopup::setDemonDifficulty(int demonDiff) {
    m_selectedDemonDiff = demonDiff;
    m_selectedDiff = 6;
    refreshDifficultyUI();
}

void MainLevelPopup::refreshSongModeUI() {
    m_normalSongNode->setVisible(!m_isCustomSong);
    m_customSongNode->setVisible(m_isCustomSong);

    auto normSpr = static_cast<ButtonSprite*>(m_normalSongTab->getNormalImage());
    auto custSpr = static_cast<ButtonSprite*>(m_customSongTab->getNormalImage());
    normSpr->updateBGImage(m_isCustomSong ? "GJ_button_04.png" : "GJ_button_01.png");
    custSpr->updateBGImage(m_isCustomSong ? "GJ_button_01.png" : "GJ_button_04.png");
}

void MainLevelPopup::onSongModeNormal(CCObject*) {
    m_isCustomSong = false;
    refreshSongModeUI();
}

void MainLevelPopup::onSongModeCustom(CCObject*) {
    m_isCustomSong = true;
    refreshSongModeUI();
}

void MainLevelPopup::refreshNormalSongLabel() {
    auto title = LevelTools::getAudioTitle(m_audioTrack);
    m_normalSongLabel->setString(fmt::format("{}: {}", m_audioTrack + 1, title).c_str());
}

void MainLevelPopup::onPrevTrack(CCObject*) {
    m_audioTrack = (m_audioTrack <= 0) ? 21 : (m_audioTrack - 1);
    refreshNormalSongLabel();
}

void MainLevelPopup::onNextTrack(CCObject*) {
    m_audioTrack = (m_audioTrack >= 21) ? 0 : (m_audioTrack + 1);
    refreshNormalSongLabel();
}

void MainLevelPopup::rebuildCustomSongWidget() {
    if (m_songWidget) {
        m_songWidget->removeFromParent();
        m_songWidget = nullptr;
    }
    if (m_songID <= 0) return;

    auto songInfo = SongInfoObject::create(m_songID);
    m_songWidget = CustomSongWidget::create(
        songInfo, nullptr, false, false, true, false, false, false, 0
    );
    if (m_songWidget) {
        m_songWidget->setScale(0.45f);
        m_songWidget->setPosition({ 65.f, 0.f });
        m_customSongNode->addChild(m_songWidget);
    }
}

void MainLevelPopup::onPickColor(CCObject*) {
    auto popup = ColorSelectPopup::create(nullptr, nullptr, nullptr);
    if (popup) {
        popup->m_delegate = this;
        popup->show();
    }
}

void MainLevelPopup::colorSelectClosed(CCNode* popup) {
    if (auto colorPopup = typeinfo_cast<ColorSelectPopup*>(popup)) {
        m_hasCustomBg = true;
        m_bgColor = colorPopup->m_colorPicker->getColorValue();
        m_colorSwatch->setColor(m_bgColor);
    }
}

void MainLevelPopup::onDefaultColor(CCObject*) {
    m_hasCustomBg = false;
    m_bgColor = { 40, 125, 255 };
    m_colorSwatch->setColor(m_bgColor);
    MainLevelManager::get().resetBgColor(m_levelID);
    Notification::create("Background color reset to default", NotificationIcon::Info)->show();
}

void MainLevelPopup::onApply(CCObject*) {
    auto& mgr = MainLevelManager::get();
    auto& ov = mgr.getOrCreateOverride(m_levelID);

    ov.hasName = true;
    ov.levelName = m_nameInput->getString();

    ov.hasDesc = true;
    ov.levelDesc = m_descInput->getString();

    ov.hasDifficulty = true;
    ov.difficulty = m_selectedDiff;
    ov.demonDifficulty = m_selectedDemonDiff;

    ov.hasSong = true;
    if (m_isCustomSong) {
        ov.songID = m_songID;
    } else {
        ov.songID = 0;
        ov.audioTrack = m_audioTrack;
    }

    ov.hasBgColor = m_hasCustomBg;
    if (m_hasCustomBg) {
        ov.bgColor = m_bgColor;
    }

    mgr.pushToGitHub([this](bool ok, std::string msg) {
        Notification::create(msg, ok ? NotificationIcon::Success : NotificationIcon::Error)->show();
        if (ok) {
            this->onClose(nullptr);
            CCDirector::sharedDirector()->replaceScene(
                CCTransitionFade::create(0.3f, LevelSelectLayer::scene(m_levelID - 1))
            );
        }
    });
}
