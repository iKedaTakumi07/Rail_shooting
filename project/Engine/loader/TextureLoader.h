#pragma once
#include <iostream>
#include <memory>
#include <string>
#include <unordered_set>

// memo : メモリ使用量が増加した時、シーンごとに読み込むTextureを取捨選択し解放機能も入れる。
// 汎用+1シーンのみの分別に変更。
// jsonでテクスチャパス"textureName"と読み込むシーン"LoadScene"で読み込むべきシーンを区別化するべきかどうか考えた方がよさそう
// 無論json以外の使えそうな拡張子を探したほうが良いカモメ?
namespace MyEngine {
enum class SceneAssetGroup {
    kCommon, // 全シーン共通
    kTitle, // タイトルシーン固有
    kTutorial, // チュートリアルのみ
    kSelect, // ステージセレクト固有
    kGamePlay, // ゲームプレイ固有
    kResult // リザルト固有
};

class TextureLoader {
public:
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class TextureLoader;
    };

    // passkeyを受け取るコンストラクタ
    explicit TextureLoader(ConstructorKey) { }

    static TextureLoader* GetInstance();

    TextureLoader(TextureLoader&) = delete;
    TextureLoader& operator=(TextureLoader&) = delete;

    /// <summary>
    /// Texture読み込み
    /// </summary>
    /// <param name="SceneName">対象のシーン</param>
    void Load(SceneAssetGroup SceneName);

private:
    /// <summary>
    /// 読み込み
    /// </summary>
    /// <param name="group">Loadから渡されたシーン</param>
    /// <returns>読み込んだパス</returns>
    std::vector<std::string> GetTexturePaths(SceneAssetGroup group) const;

private:
    friend struct std::default_delete<TextureLoader>;
    ~TextureLoader() = default;

private:
    static std::unique_ptr<TextureLoader> instance_;
    // 多重読み込み防止
    std::unordered_set<SceneAssetGroup> loadedGroups_;
};
}