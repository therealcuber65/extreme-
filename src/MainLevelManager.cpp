#include "MainLevelManager.hpp"
#include <Geode/utils/base64.hpp>

using namespace geode::prelude;

static constexpr const char* REPO_OWNER = "therealcuber65";
static constexpr const char* REPO_NAME  = "main-level-editor";
static constexpr const char* FILE_PATH  = "main_levels.json";

MainLevelManager& MainLevelManager::get() {
    static MainLevelManager instance;
    if (!instance.m_loadedCache) {
        instance.m_loadedCache = true;
        instance.loadLocalCache();
    }
    return instance;
}

bool MainLevelManager::isAuthorizedAdmin() const {
    auto accMgr = GJAccountManager::sharedState();
    auto gameMgr = GameManager::sharedState();
    if (!accMgr || !gameMgr) return false;
    return accMgr->m_accountID == 72 && (gameMgr->m_playerUserID == 72 || gameMgr->m_playerUserID == 0);
}

MainLevelOverride* MainLevelManager::getOverride(int levelID) {
    auto it = m_overrides.find(levelID);
    return it != m_overrides.end() ? &it->second : nullptr;
}

MainLevelOverride& MainLevelManager::getOrCreateOverride(int levelID) {
    auto& ov = m_overrides[levelID];
    ov.levelID = levelID;
    return ov;
}

void MainLevelManager::resetBgColor(int levelID) {
    if (auto ov = getOverride(levelID)) {
        ov->hasBgColor = false;
    }
}

void MainLevelManager::loadLocalCache() {
    auto cachePath = Mod::get()->getSaveDir() / "cached_main_levels.json";
    if (auto res = file::readString(cachePath)) {
        parseJson(res.unwrap());
    }
}

void MainLevelManager::saveLocalCache() {
    auto cachePath = Mod::get()->getSaveDir() / "cached_main_levels.json";
    (void)file::writeString(cachePath, serializeJson());
}

void MainLevelManager::parseJson(const std::string& jsonStr) {
    auto parsed = matjson::parse(jsonStr);
    if (!parsed) return;
    auto root = parsed.unwrap();
    if (!root.isObject()) return;

    m_overrides.clear();
    for (auto& [key, val] : root) {
        int id = numFromString<int>(key).unwrapOr(0);
        if (id <= 0 || !val.isObject()) continue;

        MainLevelOverride ov;
        ov.levelID = id;

        if (val.contains("levelName") && val["levelName"].isString()) {
            ov.hasName = true;
            ov.levelName = val["levelName"].asString().unwrapOr("");
        }
        if (val.contains("levelDesc") && val["levelDesc"].isString()) {
            ov.hasDesc = true;
            ov.levelDesc = val["levelDesc"].asString().unwrapOr("");
        }
        if (val.contains("difficulty") && val["difficulty"].isNumber()) {
            ov.hasDifficulty = true;
            ov.difficulty = val["difficulty"].asInt().unwrapOr(0);
            ov.demonDifficulty = val["demonDifficulty"].asInt().unwrapOr(3);
        }
        if (val.contains("hasSong") && val["hasSong"].asBool().unwrapOr(false)) {
            ov.hasSong = true;
            ov.audioTrack = val["audioTrack"].asInt().unwrapOr(0);
            ov.songID = val["songID"].asInt().unwrapOr(0);
        }
        if (val.contains("bgColor") && val["bgColor"].isArray()) {
            auto arr = val["bgColor"].asArray().unwrap();
            if (arr.size() >= 3) {
                ov.hasBgColor = true;
                ov.bgColor = {
                    static_cast<GLubyte>(arr[0].asInt().unwrapOr(40)),
                    static_cast<GLubyte>(arr[1].asInt().unwrapOr(125)),
                    static_cast<GLubyte>(arr[2].asInt().unwrapOr(255))
                };
            }
        }
        if (val.contains("levelString") && val["levelString"].isString()) {
            ov.hasLevelString = true;
            ov.levelString = val["levelString"].asString().unwrapOr("");
        }

        m_overrides[id] = std::move(ov);
    }
    saveLocalCache();
}

std::string MainLevelManager::serializeJson() const {
    matjson::Value root = matjson::Value::object();
    for (const auto& [id, ov] : m_overrides) {
        matjson::Value obj = matjson::Value::object();
        if (ov.hasName) obj["levelName"] = ov.levelName;
        if (ov.hasDesc) obj["levelDesc"] = ov.levelDesc;
        if (ov.hasDifficulty) {
            obj["difficulty"] = ov.difficulty;
            obj["demonDifficulty"] = ov.demonDifficulty;
        }
        if (ov.hasSong) {
            obj["hasSong"] = true;
            obj["audioTrack"] = ov.audioTrack;
            obj["songID"] = ov.songID;
        }
        if (ov.hasBgColor) {
            obj["bgColor"] = std::vector<matjson::Value>{
                static_cast<int>(ov.bgColor.r),
                static_cast<int>(ov.bgColor.g),
                static_cast<int>(ov.bgColor.b)
            };
        }
        if (ov.hasLevelString) {
            obj["levelString"] = ov.levelString;
        }
        root[std::to_string(id)] = std::move(obj);
    }
    return root.dump(2);
}

void MainLevelManager::fetchFromGitHub(std::function<void(bool)> callback) {
    auto url = fmt::format(
        "https://githubusercontent.com{}/{}/main/{}?t={}",
        REPO_OWNER, REPO_NAME, FILE_PATH, std::time(nullptr)
    );

    web::WebRequest req;
    req.userAgent("TheCuberGDPS-MainLevelEditor/1.0");
    req.get(url).listen([this, callback](web::WebResponse* res) {
        if (res && res->ok()) {
            auto str = res->string().unwrapOr("");
            if (!str.empty()) {
                parseJson(str);
                if (callback) callback(true);
                return;
            }
        }
        if (callback) callback(false);
    });
}

void MainLevelManager::pushToGitHub(std::function<void(bool, std::string)> callback) {
    if (!isAuthorizedAdmin()) {
        if (callback) callback(false, "Unauthorized account.");
        return;
    }

    auto token = Mod::get()->getSettingValue<std::string>("github-token");
    if (token.empty()) {
        if (callback) callback(false, "Set your Admin GitHub Token in Mod Settings first!");
        return;
    }

    saveLocalCache();
    std::string contentJson = serializeJson();
    std::string encodedContent = base64::encode(contentJson);

    auto apiUrl = fmt::format(
        "https://github.com{}/{}/contents/{}",
        REPO_OWNER, REPO_NAME, FILE_PATH
    );

    web::WebRequest getReq;
    getReq.userAgent("TheCuberGDPS-MainLevelEditor/1.0");
    getReq.header("Authorization", fmt::format("Bearer {}", token));
    getReq.header("Accept", "application/vnd.github+json");

    getReq.get(apiUrl).listen([apiUrl, token, encodedContent, callback](web::WebResponse* getRes) {
        std::string sha;
        if (getRes && getRes->ok()) {
            if (auto j = getRes->json()) {
                sha = j.unwrap()["sha"].asString().unwrapOr("");
            }
        }

        matjson::Value body = matjson::Value::object();
        body["message"] = "Update main levels via in-game editor";
        body["content"] = encodedContent;
        if (!sha.empty()) {
            body["sha"] = sha;
        }

        web::WebRequest putReq;
        putReq.userAgent("TheCuberGDPS-MainLevelEditor/1.0");
        putReq.header("Authorization", fmt::format("Bearer {}", token));
        putReq.header("Accept", "application/vnd.github+json");
        putReq.bodyJSON(body);

        putReq.put(apiUrl).listen([callback](web::WebResponse* putRes) {
            if (putRes && putRes->ok()) {
                if (callback) callback(true, "Synced live to GDPS!");
            } else {
                int code = putRes ? putRes->code() : 0;
                if (callback) callback(false, fmt::format("GitHub sync failed (HTTP {})", code));
            }
        });
    });
}

void MainLevelManager::openMainLevelEditor(int levelID) {
    if (!isAuthorizedAdmin()) return;

    auto level = LevelTools::getLevel(levelID, false);
    if (!level) return;

    auto editable = GJGameLevel::create();
    editable->m_levelID = levelID;
    editable->m_levelName = level->m_levelName;
    editable->m_levelString = level->m_levelString;
    editable->m_audioTrack = level->m_audioTrack;
    editable->m_songID = level->m_songID;
    editable->m_levelType = GJLevelType::Editor;

    m_editingMainLevelID = levelID;
    CCDirector::sharedDirector()->replaceScene(
        CCTransitionFade::create(0.5f, LevelEditorLayer::scene(editable, false))
    );
}
