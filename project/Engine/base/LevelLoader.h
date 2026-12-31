#pragma once
#include "Math.h"
#include <memory>
#include <string>
#include <vector>

namespace MyEngine {

/**
 * @brief JSON形式のレベルファイルから読み込んだシーン配置データを保持する構造体
 */
struct LevelData {
    /**
     * @brief レベル内に配置される個別オブジェクトのファイル名とトランスフォーム情報
     */
    struct ObjectData {
        std::string fileName;
        Vector3 translation;
        Vector3 rotation;
        Vector3 scaling;
    };

    std::vector<ObjectData> objects;
};

/**
 * @brief JSON形式のレベルデータを読み込みLevelDataへ変換するローダークラス
 */
class LevelLoader {
public:
    // --- 定数 ---
    static const std::string kDefaultBaseDirectory;
    static const std::string kExtension;

    // --- 読み込み ---
    /// <summary>
    /// 指定されたパスのJSONレベルファイルを読み込み、LevelDataを生成して返す
    /// </summary>
    /// <param name="DefaultBaseDirectory">ベースディレクトリパス</param>
    /// <param name="fileName">ファイル名（拡張子なし）</param>
    /// <param name="Extension">拡張子（例: ".json"）</param>
    /// <returns>読み込まれたLevelDataのunique_ptr</returns>
    static std::unique_ptr<LevelData> Load(const std::string& DefaultBaseDirectory, const std::string& fileName, const std::string& Extension);
};
}