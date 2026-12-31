#pragma once
#include <fstream>
#include <string>
#include <vector>
#include <xaudio2.h>

#pragma comment(lib, "xaudio2.lib")

namespace MyEngine {

/**
 * @brief WAVファイルのチャンクヘッダー情報を保持する構造体
 */
struct ChunkHeader {
    char id[4];
    int32_t size;
};

/**
 * @brief WAVファイルのRIFFヘッダー情報を保持する構造体
 */
struct RiffHeader {
    ChunkHeader chunk;
    char type[4];
};

/**
 * @brief WAVファイルのフォーマットチャンク情報を保持する構造体
 */
struct FormatChunk {
    ChunkHeader chunk;
    WAVEFORMATEX fmt;
};

/**
 * @brief 読み込んだ音声の波形フォーマットおよびPCMデータバッファを保持する構造体
 */
struct SoundData {
    WAVEFORMATEX wfex;
    std::vector<BYTE> buffer;
};

/**
 * @brief Media Foundationを用いて音声ファイルを読み込み・保持するクラス
 *
 * 音声ファイルをPCM形式へデコードしてSoundDataとして保持し、解放処理を提供する。
 */
class Sound {
public:
    // --- コンストラクタ / デストラクタ ---
    /// <summary>
    /// デフォルトコンストラクタ
    /// </summary>
    Sound() = default;

    /// <summary>
    /// デストラクタ（保持している音声データを解放する）
    /// </summary>
    ~Sound() { Unload(); }

    // --- 読み込み / 解放 ---
    /// <summary>
    /// 音声ファイルを読み込み、PCM形式にデコードしてメモリへ格納する
    /// </summary>
    /// <param name="filename">読み込む音声ファイルのパス</param>
    /// <returns>読み込みに成功した場合は true、失敗した場合は false</returns>
    bool SoundLoadFile(const std::string& filename);

    /// <summary>
    /// 保持している音声データバッファおよびフォーマット情報を解放・クリアする
    /// </summary>
    void Unload();

    // --- Getter ---
    /// <summary>
    /// 読み込んだ音声データを取得する
    /// </summary>
    /// <returns>SoundDataへの定数参照</returns>
    const SoundData& GetSoundData() const { return soundData_; }

private:
    // --- 音声データ ---
    SoundData soundData_ { };
};
}