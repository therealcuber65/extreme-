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
