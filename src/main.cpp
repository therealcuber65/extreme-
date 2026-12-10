#include <Geode/Geode.hpp>
#include <Geode/modify/LevelTools.hpp>
#include <Geode/modify/LevelPage.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "MainLevelManager.hpp"
#include "MainLevelPopup.hpp"

using namespace geode::prelude;

static GJDifficulty intToDifficulty(int diff) {
    switch (diff) {
        case 1: return GJDifficulty::Easy;
        case 2: return GJDifficulty::Normal;
        case 3: return GJDifficulty::Hard;
        case 4: return GJDifficulty::Harder;
        case 5: return GJDifficulty::Insane;
        case 6: return GJDifficulty::Demon;
        case 7: return GJDifficulty::Auto;
        default: return GJDifficulty::NA;
    }
}

// 1. Apply synced overrides to main levels
class $modify(CustomLevelTools, LevelTools) {
    static GJGameLevel* getLevel(int id, bool noString) {
        auto level = LevelTools::getLevel(id, noString);
        if (!level) return level;

        if (auto ov = MainLevelManager::get().getOverride(id)) {
            if (ov->hasName && !ov->levelName.empty()) {
                level->m_levelName = ov->levelName;
            }
            if (ov->hasDesc) {
                level->m_levelDesc = ov->levelDesc;
            }
            if (ov->hasDifficulty) {
                if (ov->difficulty == 7) {
                    level->m_autoLevel = true;
                    level->m_demon = 0;
                    level->m_difficulty = GJDifficulty::Auto;
                } else if (ov->difficulty == 6) {
                    level->m_autoLevel = false;
                    level->m_demon = 1;
                    level->m_demonDifficulty = ov->demonDifficulty;
                    level->m_difficulty = GJDifficulty::Demon;
                } else {
                    level->m_autoLevel = false;
                    level->m_demon = 0;
                    level->m_difficulty = intToDifficulty(ov->difficulty);
                }
            }
            if (ov->hasSong) {
                if (ov->songID > 0) {
                    level->m_songID = ov->songID;
                } else {
                    level->m_songID = 0;
                    level->m_audioTrack = ov->audioTrack;
                }
            }
            if (!noString && ov->hasLevelString && !ov->levelString.empty()) {
                level->m_levelString = ov->levelString;
            }
        }
        return level;
    }
};

// 2. Add semi-transparent Left Editor Button & Right Pencil Button on Main Level Cards (Account 72 only)
class $modify(CustomLevelPage, LevelPage) {
    struct Fields {
        int m_levelID = 0;
    };

    void updateDynamicPage(GJGameLevel* level) {
        LevelPage::updateDynamicPage(level);
        if (!level || level->m_levelID <= 0) return;

        m_fields->m_levelID = level->m_levelID;

        if (!MainLevelManager::get().isAuthorizedAdmin()) return;
        if (this->getChildByID("admin-main-level-menu")) return;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto menu = CCMenu::create();
        menu->setID("admin-main-level-menu");
        menu->setPosition({ 0.f, 0.f });
        this->addChild(menu, 20);

        // Left semi-transparent Editor button (left of the level card, above the white page arrow)
        auto editSpr = CCSprite::createWithSpriteFrameName("GJ_editBtn_001.png");
        editSpr->setScale(0.55f);
        editSpr->setOpacity(125);
        auto editBtn = CCMenuItemSpriteExtra::create(
            editSpr, this, menu_selector(CustomLevelPage::onAdminEditLevel)
        );
        editBtn->setID("admin-edit-btn");
        editBtn->setPosition({ winSize.width / 2.f - 195.f, winSize.height / 2.f + 55.f });
        menu->addChild(editBtn);

        // Right semi-transparent Pencil button (right of the level card, above the white page arrow)
        auto pencilSpr = CCSprite::createWithSpriteFrameName("GJ_editModeBtn_001.png");
        pencilSpr->setScale(0.75f);
        pencilSpr->setOpacity(125);
        auto pencilBtn = CCMenuItemSpriteExtra::create(
            pencilSpr, this, menu_selector(CustomLevelPage::onAdminSettingsPopup)
        );
        pencilBtn->setID("admin-pencil-btn");
        pencilBtn->setPosition({ winSize.width / 2.f + 195.f, winSize.height / 2.f + 55.f });
        menu->addChild(pencilBtn);
    }

    void onAdminEditLevel(CCObject*) {
        if (m_fields->m_levelID > 0) {
            MainLevelManager::get().openMainLevelEditor(m_fields->m_levelID);
        }
    }

    void onAdminSettingsPopup(CCObject*) {
        if (m_fields->m_levelID > 0) {
            MainLevelPopup::create(m_fields->m_levelID)->show();
        }
    }
};

// 3. Fetch live updates when opening Main Levels & apply custom background color per page
class $modify(CustomLevelSelectLayer, LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) return false;

        MainLevelManager::get().fetchFromGitHub([](bool updated) {});

        applyCustomBg(page + 1);
        return true;
    }

    void scrollLayerMoved(CCPoint pos) {
        LevelSelectLayer::scrollLayerMoved(pos);
        if (m_scrollLayer) {
            applyCustomBg(m_scrollLayer->m_page + 1);
        }
    }

    void applyCustomBg(int levelID) {
        if (auto ov = MainLevelManager::get().getOverride(levelID)) {
            if (ov->hasBgColor && m_background) {
                m_background->setColor(ov->bgColor);
            }
        }
    }
};

// 4. Replace Moderator Editor button in LevelInfoLayer with clean Admin Editor button (Account 72 only)
class $modify(CustomLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        if (!MainLevelManager::get().isAuthorizedAdmin()) return true;
        if (!level || level->m_levelType != GJLevelType::Local) return true;

        if (auto leftMenu = this->getChildByID("left-side-menu")) {
            if (auto oldEdit = leftMenu->getChildByID("edit-button")) {
                oldEdit->removeFromParent();
            }

            auto editSpr = CCSprite::createWithSpriteFrameName("GJ_editBtn_001.png");
            editSpr->setScale(0.85f);
            auto editBtn = CCMenuItemSpriteExtra::create(
                editSpr, this, menu_selector(CustomLevelInfoLayer::onAdminLevelInfoEdit)
            );
            editBtn->setID("admin-info-edit-btn");
            leftMenu->addChild(editBtn);
            leftMenu->updateLayout();
        }

        return true;
    }

    void onAdminLevelInfoEdit(CCObject*) {
        if (m_level) {
            MainLevelManager::get().openMainLevelEditor(m_level->m_levelID);
        }
    }
};

// 5. Auto-sync levelString immediately when Account 72 saves inside the Editor
class $modify(CustomEditorPauseLayer, EditorPauseLayer) {
    void saveLevel() {
        EditorPauseLayer::saveLevel();

        int mainID = MainLevelManager::get().getCurrentlyEditingMainLevel();
        if (mainID > 0 && MainLevelManager::get().isAuthorizedAdmin() && m_editorLayer && m_editorLayer->m_level) {
            auto& mgr = MainLevelManager::get();
            auto& ov = mgr.getOrCreateOverride(mainID);
            ov.hasLevelString = true;
            ov.levelString = m_editorLayer->m_level->m_levelString;

            mgr.pushToGitHub([](bool ok, std::string msg) {
                Notification::create(msg, ok ? NotificationIcon::Success : NotificationIcon::Error)->show();
            });
        }
    }

    void onExitEditor(CCObject* sender) {
        int mainID = MainLevelManager::get().getCurrentlyEditingMainLevel();
        MainLevelManager::get().setCurrentlyEditingMainLevel(0);
        EditorPauseLayer::onExitEditor(sender);

        if (mainID > 0) {
            CCDirector::sharedDirector()->replaceScene(
                CCTransitionFade::create(0.3f, LevelSelectLayer::scene(mainID - 1))
            );
        }
    }
};

// 6. Bypass RobTop's main level anti-tamper check so custom main levels never kick players out
class $modify(CustomPlayLayer, PlayLayer) {
    void verifyLevelIntegrity(gd::string verifyString, int levelID) {
        if (MainLevelManager::get().getOverride(levelID) != nullptr) {
            return;
        }
        PlayLayer::verifyLevelIntegrity(verifyString, levelID);
    }
};
