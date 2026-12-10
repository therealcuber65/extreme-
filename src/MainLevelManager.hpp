#pragma once

#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include <map>
#include <string>

struct MainLevelOverride {
    int levelID = 0;
    bool hasName = false;
    std::string levelName;
    bool hasDesc = false;
    std::string levelDesc;
    bool hasDifficulty = false;
    int difficulty = 0;      // 0: NA, 1: Easy, 2: Normal, 3: Hard, 4: Harder, 5: Insane, 6: Demon, 7: Auto
    int demonDifficulty = 3; // 3: Easy, 4: Medium, 0: Hard, 5: Insane, 6: Extreme
    bool hasSong = false;
    int audioTrack = 0;
    int songID = 0;
    bool hasBgColor = false;
    cocos2d::ccColor3B bgColor = { 40, 125, 255 };
    bool hasLevelString = false;
    std::string levelString;
};

class MainLevelManager {
public:
    static MainLevelManager& get();

    bool isAuthorizedAdmin() const;
    void fetchFromGitHub(std::function<void(bool)> callback = nullptr);
    void pushToGitHub(std::function<void(bool, std::string)> callback = nullptr);

    MainLevelOverride* getOverride(int levelID);
    MainLevelOverride& getOrCreateOverride(int levelID);
    void resetBgColor(int levelID);

    int getCurrentlyEditingMainLevel() const { return m_editingMainLevelID; }
    void setCurrentlyEditingMainLevel(int id) { m_editingMainLevelID = id; }

    void openMainLevelEditor(int levelID);

private:
    MainLevelManager() = default;
    void loadLocalCache();
    void saveLocalCache();
    void parseJson(const std::string& jsonStr);
    std::string serializeJson() const;

    std::map<int, MainLevelOverride> m_overrides;
    int m_editingMainLevelID = 0;
    bool m_loadedCache = false;
};
