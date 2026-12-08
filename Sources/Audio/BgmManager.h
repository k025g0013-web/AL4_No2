#pragma once

#include "KamataEngine.h"

#include "Asset/AssetManager.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

// ゲーム内の BGM の一覧。Resources/audios/ の bgm_*.mp3 に対応する。
enum class Bgm {
    kTitle,    // bgm_title.mp3      タイトル画面(チュートリアル中も、これを流し続ける)
    kBattle,   // bgm_battle.mp3     ボス戦
    kClear,    // bgm_clear.mp3      クリア画面
    kGameOver, // bgm_game_over.mp3  ゲームオーバー画面
    kCount,
};

// BGM を鳴らす窓口。同時に鳴らすのは1曲だけで、曲が変わるときは前の曲をフェードアウトさせる。
// (ヘッダだけで完結しているので、プロジェクトへ追加するファイルはこの1つだけ)
//
//   BgmManager::Play(Bgm::kTitle);   … 同じ曲がすでに鳴っているなら何もしない(シーンをまたいでも途切れない)
//   BgmManager::Stop();              … フェードアウトして止める
//   BgmManager::Update();            … 毎フレーム呼ぶ(SceneManager::Update から呼んでいる)
class BgmManager {
public:
    // 曲を鳴らす(ループ)。別の曲が鳴っていれば、そちらはフェードアウトする。
    //   fadeSeconds … 前の曲が消えて、この曲が始まるまでの時間(秒)。0 なら、すぐ切り替える
    static void Play(Bgm bgm, float fadeSeconds = 0.8f) {
        State &state = GetState();

        // 同じ曲が鳴っているなら、そのまま続ける
        if (state.hasCurrent && state.current == bgm) {
            return;
        }

        FadeOutCurrent(fadeSeconds);

        const Entry &entry = GetEntry(bgm);
        const uint32_t handle = AssetManager::GetInstance()->GetAudioHandle(entry.file);
        const bool fadeIn = fadeSeconds > 0.0f;

        state.voice = KamataEngine::Audio::GetInstance()->PlayWave(
            handle, true, fadeIn ? 0.0f : entry.volume * kMasterVolume);
        state.current = bgm;
        state.hasCurrent = true;
        state.gain = fadeIn ? 0.0f : 1.0f;
        state.fadeInRate = fadeIn ? 1.0f / fadeSeconds : 0.0f;
    }

    // 鳴っている曲を、フェードアウトして止める(登場演出など、曲を鳴らさない場面へ入るとき)
    static void Stop(float fadeSeconds = 0.8f) {
        FadeOutCurrent(fadeSeconds);
    }

    // 毎フレーム呼ぶ。フェードインとフェードアウトを進める
    static void Update() {
        State &state = GetState();
        KamataEngine::Audio *audio = KamataEngine::Audio::GetInstance();

        // 鳴っている曲のフェードイン
        if (state.hasCurrent && state.gain < 1.0f) {
            state.gain = (std::min)(state.gain + state.fadeInRate * kFrameSeconds, 1.0f);
            audio->SetVolume(state.voice, GetEntry(state.current).volume * kMasterVolume * state.gain);
        }

        // 消えていく曲のフェードアウト
        for (Fading &fading : state.fading) {
            if (!fading.active) {
                continue;
            }
            fading.gain -= fading.rate * kFrameSeconds;
            if (fading.gain <= 0.0f) {
                audio->StopWave(fading.voice);
                fading.active = false;
            } else {
                audio->SetVolume(fading.voice, fading.volume * fading.gain);
            }
        }
    }

private:
    // BGM 全体の音量(0〜1)
    static constexpr float kMasterVolume = 1.0f;
    static constexpr float kFrameSeconds = 1.0f / 60.0f;
    static constexpr size_t kMaxFading = 4;

    struct Entry {
        const char *file; // Resources からの相対パス
        float volume;     // この曲の音量(0〜1)
    };

    struct Fading {
        bool active = false;
        uint32_t voice = 0;
        float volume = 0.0f; // 消え始める前の音量
        float gain = 0.0f;   // 1 → 0 へ下がる
        float rate = 0.0f;   // 1秒あたりの gain の減り
    };

    struct State {
        bool hasCurrent = false;
        Bgm current = Bgm::kTitle;
        uint32_t voice = 0;
        float gain = 1.0f;       // 0 → 1 へ上がる(フェードイン)
        float fadeInRate = 0.0f; // 1秒あたりの gain の増え
        Fading fading[kMaxFading];
    };

    // 鳴っている曲を、フェードアウトへ回す(0秒なら、すぐ止める)
    static void FadeOutCurrent(float fadeSeconds) {
        State &state = GetState();
        if (!state.hasCurrent) {
            return;
        }
        state.hasCurrent = false;

        KamataEngine::Audio *audio = KamataEngine::Audio::GetInstance();
        if (fadeSeconds <= 0.0f) {
            audio->StopWave(state.voice);
            return;
        }

        // 空いている枠へ入れる。なければ、いちばん古い曲を止めて使う
        Fading *slot = nullptr;
        for (Fading &fading : state.fading) {
            if (!fading.active) {
                slot = &fading;
                break;
            }
        }
        if (slot == nullptr) {
            slot = &state.fading[0];
            audio->StopWave(slot->voice);
        }

        slot->active = true;
        slot->voice = state.voice;
        slot->volume = GetEntry(state.current).volume * kMasterVolume;
        slot->gain = state.gain; // フェードインの途中でも、その音量から下げる
        slot->rate = 1.0f / fadeSeconds;
    }

    // ---- 調整用の表(Bgm の並びと同じ順) ----
    static const Entry &GetEntry(Bgm bgm) {
        static const Entry kTable[] = {
            { "audios/bgm_title.mp3",     1.0f }, // kTitle
            { "audios/bgm_battle.mp3",    1.0f }, // kBattle
            { "audios/bgm_clear.mp3",     1.0f }, // kClear
            { "audios/bgm_game_over.mp3", 1.0f }, // kGameOver
        };
        static_assert(sizeof(kTable) / sizeof(kTable[0]) == static_cast<size_t>(Bgm::kCount),
            "BGM の表の数が、enum Bgm と合っていません");
        return kTable[static_cast<size_t>(bgm)];
    }

    static State &GetState() {
        static State state;
        return state;
    }
};
