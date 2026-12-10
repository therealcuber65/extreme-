#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include "MainLevelManager.hpp"

class MainLevelPopup : public geode::Popup<int>, public ColorSelectDelegate {
protected:
    int m_levelID = 0;

    geode::TextInput* m_nameInput = nullptr;
    geode::TextInput* m_descInput = nullptr;

    int m_selectedDiff = 0;      // 0..7
    int m_selectedDemonDiff = 3; // 3,4,0,5,6
    std::vector<CCMenuItemSpriteExtra*> m_diffButtons;
    cocos2d::CCSprite* m_demonFaceSprite = nullptr;

    bool m_isCustomSong = false;
    int m_audioTrack = 0;
    int m_songID = 0;
    CCMenuItemSpriteExtra* m_normalSongTab = nullptr;
    CCMenuItemSpriteExtra* m_customSongTab = nullptr;
    cocos2d::CCNode* m_normalSongNode = nullptr;
    cocos2d::CCNode* m_customSongNode = nullptr;
    cocos2d::CCLabelBMFont* m_normalSongLabel = nullptr;
    geode::TextInput* m_customSongInput = nullptr;
    CustomSongWidget* m_songWidget = nullptr;

    bool m_hasCustomBg = false;
    cocos2d::ccColor3B m_bgColor = { 40, 125, 255 };
    cocos2d::CCSprite* m_colorSwatch = nullptr;

    bool setup(int levelID) override;
    void refreshDifficultyUI();
    void refreshSongModeUI();
    void refreshNormalSongLabel();
    void rebuildCustomSongWidget();
    void openDemonSubPopup();

    void onSelectDiff(cocos2d::CCObject* sender);
    void onSongModeNormal(cocos2d::CCObject*);
    void onSongModeCustom(cocos2d::CCObject*);
    void onPrevTrack(cocos2d::CCObject*);
    void onNextTrack(cocos2d::CCObject*);
    void onPickColor(cocos2d::CCObject*);
    void onDefaultColor(cocos2d::CCObject*);
    void onApply(cocos2d::CCObject*);

    void colorSelectClosed(cocos2d::CCNode* popup) override;

public:
    static MainLevelPopup* create(int levelID);
    void setDemonDifficulty(int demonDiff);
};
