#pragma once
#include <fstream>
#include <mutex>
#include <unordered_set>
#include <vector>
#include <wrl.h>
#include <xaudio2.h>

#pragma comment(lib, "xaudio2.lib")

namespace MyEngine {
class Sound;

/**
 * @brief XAudio2のソースボイスからの再生イベントを受け取るコールバッククラス
 *
 * バッファ再生終了時にAudioクラスへボイスの破棄予約を通知する。
 */
class VoiceCallback : public IXAudio2VoiceCallback {
public:
    // --- コンストラクタ / デストラクタ ---
    /// <summary>
    /// Audioインスタンスを受け取るコンストラクタ
    /// </summary>
    /// <param name="audio">通知先のAudioインスタンス</param>
    VoiceCallback(class Audio* audio)
        : audio_(audio)
    {
    }

    /// <summary>
    /// デストラクタ
    /// </summary>
    ~VoiceCallback() = default;

    // --- IXAudio2VoiceCallback オーバーライド ---
    /// <summary>
    /// ボイス処理パス開始時のコールバック（未使用）
    /// </summary>
    STDMETHOD_(void, OnVoiceProcessingPassStart)(UINT32) override { }

    /// <summary>
    /// ボイス処理パス終了時のコールバック（未使用）
    /// </summary>
    STDMETHOD_(void, OnVoiceProcessingPassEnd)() override { }

    /// <summary>
    /// ストリーム終了時のコールバック（未使用）
    /// </summary>
    STDMETHOD_(void, OnStreamEnd)() override { }

    /// <summary>
    /// バッファ再生開始時のコールバック（未使用）
    /// </summary>
    STDMETHOD_(void, OnBufferStart)(void*) override { }

    /// <summary>
    /// バッファ再生終了時に呼び出され、該当ボイスを破棄予約リストへ登録する
    /// </summary>
    /// <param name="pBufferContext">再生終了したソースボイスへのポインタ</param>
    STDMETHOD_(void, OnBufferEnd)(void* pBufferContext) override;

    /// <summary>
    /// ループ終端到達時のコールバック（未使用）
    /// </summary>
    STDMETHOD_(void, OnLoopEnd)(void*) override { }

    /// <summary>
    /// ボイスエラー発生時のコールバック（未使用）
    /// </summary>
    STDMETHOD_(void, OnVoiceError)(void*, HRESULT) override { }

private:
    // --- 外部システム参照 ---
    Audio* audio_ = nullptr;
};

/**
 * @brief XAudio2とMedia Foundationを用いたサウンド再生を管理するシングルトンクラス
 *
 * マスターボイスの管理、サウンドデータの再生、再生終了したソースボイスの安全な解放を行う。
 */
class Audio {
public:
    // --- コンストラクタ / デストラクタ / シングルトン管理 ---
    /// <summary>
    /// コンストラクタ
    /// </summary>
    Audio();

    /// <summary>
    /// デストラクタ（終了処理を呼び出す）
    /// </summary>
    ~Audio() { Finalize(); }

    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    /// <returns>Audioのインスタンス</returns>
    static Audio* GetInstance();

    // --- ライフサイクル ---
    /// <summary>
    /// Media FoundationおよびXAudio2を初期化し、マスターボイスを生成する
    /// </summary>
    /// <returns>初期化に成功した場合は true、失敗した場合は false</returns>
    bool Initialize();

    /// <summary>
    /// 再生中の全ボイスとXAudio2・Media Foundationのリソースを解放する
    /// </summary>
    void Finalize();

    /// <summary>
    /// 再生が終了して破棄予約されたソースボイスを安全に停止・解放する
    /// </summary>
    void Update();

    // --- 再生・ボイス管理 ---
    /// <summary>
    /// 指定したサウンドデータを再生する
    /// </summary>
    /// <param name="sound">再生するSoundオブジェクト</param>
    /// <param name="volume">音量（0.0f〜1.0f）</param>
    /// <param name="isLoop">ループ再生を行う場合は true</param>
    /// <returns>再生開始に成功した場合は true、失敗した場合は false</returns>
    IXAudio2SourceVoice* Play(const Sound& sound, float volume = 1.0f, bool isLoop = false);

    /// <summary>
    /// 指定したボイスを停止
    /// </summary>
    /// <param name="voice"></param>
    void StopVoice(IXAudio2SourceVoice* voice);

    /// <summary>
    /// 全てのボイスを停止
    /// </summary>
    void StopAll();

    /// <summary>
    /// 再生終了したソースボイスを解放予約リストへスレッドセーフに追加する
    /// </summary>
    /// <param name="voice">解放予約するソースボイスへのポインタ</param>
    void MarkVoiceForDeletion(IXAudio2SourceVoice* voice);

    /// <summary>
    /// 生存確認
    /// </summary>
    /// <param name="voice">対象のボイス</param>
    /// <returns></returns>
    bool IsVoiceActive(IXAudio2SourceVoice* voice) const;

private:
    // --- XAudio2 リソース ---
    Microsoft::WRL::ComPtr<IXAudio2> xAudio2_;
    IXAudio2MasteringVoice* masterVoice_ = nullptr;
    VoiceCallback voiceCallback_;

    // --- 再生中ボイス管理・同期 ---
    std::unordered_set<IXAudio2SourceVoice*> activeVoices_;
    std::vector<IXAudio2SourceVoice*> finishedVoices_;
    mutable std::mutex voiceMutex_;
};
}