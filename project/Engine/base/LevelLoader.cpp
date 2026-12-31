#include "LevelLoader.h"
#include "../resources/nlohmann/json.hpp"
#include <cassert>
#include <fstream>

namespace MyEngine {
std::unique_ptr<LevelData> LevelLoader::Load(const std::string& DefaultBaseDirectory, const std::string& fileName, const std::string& Extension)
{
    // フルパスを構築してファイルを開く
    const std::string fullpath = DefaultBaseDirectory + fileName + Extension;
    std::ifstream file { };
    file.open(fullpath);
    if (file.fail()) {
        assert(0);
    }

    // JSONデータをパース
    nlohmann::json deserialized;
    file >> deserialized;

    // シーンレベルデータとして正しい形式か検証
    assert(deserialized.is_object());
    assert(deserialized.contains("name"));
    assert(deserialized["name"].is_string());

    std::string name = deserialized["name"].get<std::string>();
    assert(name.compare("scene") == 0);

    std::unique_ptr<LevelData> levelData = std::make_unique<LevelData>();

    // 配置オブジェクト一覧を走査してLevelDataへ格納
    for (nlohmann::json& object : deserialized["objects"]) {
        assert(object.contains("type"));
        std::string type = object["type"].get<std::string>();

        if (type.compare("MESH") == 0) {
            levelData->objects.emplace_back(LevelData::ObjectData { });
            LevelData::ObjectData& objectData = levelData->objects.back();

            if (object.contains("file_name")) {
                objectData.fileName = object["file_name"].get<std::string>();

                // 右手系（Blender等）から左手系（DirectX）へ軸変換してトランスフォームを格納
                nlohmann::json& transform = object["transform"];

                objectData.translation.x = (float)transform["translation"][0];
                objectData.translation.y = (float)transform["translation"][2];
                objectData.translation.z = (float)transform["translation"][1];

                objectData.rotation.x = -(float)transform["rotation"][0];
                objectData.rotation.y = -(float)transform["rotation"][2];
                objectData.rotation.z = -(float)transform["rotation"][1];

                objectData.scaling.x = (float)transform["scaling"][0];
                objectData.scaling.y = (float)transform["scaling"][2];
                objectData.scaling.z = (float)transform["scaling"][1];
            }
        }
    }

    return levelData;
}
}