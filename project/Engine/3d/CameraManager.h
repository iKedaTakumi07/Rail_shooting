#pragma once
#include "Camera.h"
#include <memory>
#include <string>
#include <unordered_map>

namespace MyEngine {

/**
 * @brief 複数のCameraインスタンスを名前付きで管理するシングルトンクラス
 *
 * カメラの作成・登録・取得・一括更新・削除、およびアクティブカメラの切り替えを行う。
 */
class CameraManager {
public:
    /**
     * @brief CameraManagerのコンストラクタ呼び出しをクラス内部に制限するための鍵クラス
     */
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class CameraManager;
    };

    // --- コンストラクタ / シングルトン管理 ---
    /// <summary>
    /// passkeyを受け取るコンストラクタ
    /// </summary>
    explicit CameraManager(ConstructorKey) { }

    CameraManager(const CameraManager&) = delete;
    CameraManager& operator=(const CameraManager&) = delete;

    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    /// <returns>CameraManagerのインスタンス</returns>
    static CameraManager* GetInstance();

    // --- ライフサイクル ---
    /// <summary>
    /// アクティブなカメラの行列を更新する
    /// </summary>
    void Update();

    /// <summary>
    /// 登録されている全てのカメラを削除する
    /// </summary>
    void Clear();

    // --- カメラ管理 ---
    /// <summary>
    /// 新しいカメラを作成して名前付きで登録する
    /// </summary>
    /// <param name="name">カメラ名（重複不可）</param>
    /// <returns>作成したカメラへのポインタ</returns>
    Camera* CreateCamera(const std::string& name);

    /// <summary>
    /// 既存のカメラインスタンスを名前付きで登録する
    /// </summary>
    /// <param name="name">カメラ名</param>
    /// <param name="camera">登録するカメラの所有権</param>
    void AddCamera(const std::string& name, std::unique_ptr<Camera> camera);

    // --- Getter ---
    /// <summary>
    /// 名前からカメラを取得する
    /// </summary>
    /// <param name="name">取得するカメラ名</param>
    /// <returns>該当カメラへのポインタ（未登録時は nullptr）</returns>
    Camera* GetCamera(const std::string& name) const;

    /// <summary>
    /// 現在アクティブなカメラを取得する
    /// </summary>
    /// <returns>アクティブカメラへのポインタ</returns>
    Camera* GetActiveCamera() const { return activeCamera_; }

    /// <summary>
    /// 現在アクティブなカメラの名前を取得する
    /// </summary>
    /// <returns>アクティブカメラ名</returns>
    const std::string& GetActiveCameraName() const { return activeCameraName_; }

    // --- Setter ---
    /// <summary>
    /// アクティブなカメラを切り替え、各描画システムへ反映する
    /// </summary>
    /// <param name="name">切り替えるカメラ名</param>
    void SetActiveCamera(const std::string& name);

private:
    friend struct std::default_delete<CameraManager>;

    /// <summary>
    /// デストラクタ
    /// </summary>
    ~CameraManager() = default;

private:
    // --- シングルトン ---
    static std::unique_ptr<CameraManager> instance_;

    // --- カメラ管理データ ---
    std::unordered_map<std::string, std::unique_ptr<Camera>> cameras_;
    Camera* activeCamera_ = nullptr;
    std::string activeCameraName_ = "";
};
}