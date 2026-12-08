#pragma once

#include "KamataEngine.h"

#include "Asset/AssetManager.h"

#include <chrono>
#include <cstddef>
#include <cstdint>

// ゲーム内の効果音(SE)の一覧。Resources/audios/ の se_*.mp3 に対応する。
enum class Se {
    kBossDamage,    // se_boss_damage.mp3   ボスのパーツ(手・コア)がダメージを受けた
    kBossLaser,     // se_boss_laser.mp3    レーザーが実体化した(予告線が終わって、当たり判定が出る瞬間)
    kBossRoar,      // se_boss_roar.mp3     登場演出の咆哮
    kBossShot,      // se_boss_shot.mp3     ボスが弾を撃った(1回の発射につき1回)
    kMenuDecide,    // se_menu_decide.mp3   メニューの決定
    kMenuSelect,    // se_menu_select.mp3   メニューのカーソル移動
    kPlayerDamage,  // se_player_damage.mp3 プレイヤーが被弾した
    kPlayerShot,    // se_player_shot.mp3   プレイヤーが弾を撃った
    kTargetLock,    // se_target_rock.mp3   ロックオンした・対象を切り替えた
    kTutorialClear, // se_tutorial_clear.mp3 チュートリアルを全部終えた
    kImpact,        // se_impact.mp3        登場演出で、ボスの身体・手が着地した衝撃
    kCount,
};

// SE を鳴らす窓口。どこからでも SeManager::Play(Se::kPlayerShot); と呼ぶだけで鳴る。
// (ヘッダだけで完結しているので、プロジェクトへ追加するファイルはこの1つだけ)
//
// 音声データの読み込みは AssetManager が行う(PreloadAll で事前に読み込み済みなら、ここでは読み込まない)。
// 音の大きさ・連打の間隔は、下の GetEntry() の表で調整する。
class SeManager {
public:
    // 鳴らす。minInterval より短い間隔で呼ばれたら、鳴らさない(連続ヒットで音が重なりすぎないように)
    //   volumeScale … 表の音量に掛ける倍率。同じ SE を、場面によって小さく鳴らしたいときに使う
    static void Play(Se se, float volumeScale = 1.0f) {
        const Entry &entry = GetEntry(se);
        State &state = GetState(se);

        const Clock::time_point now = Clock::now();
        if (state.lastPlayed.used && Seconds(now - state.lastPlayed.time) < entry.minInterval) {
            return;
        }

        const uint32_t handle = AssetManager::GetInstance()->GetAudioHandle(entry.file);
        const uint32_t voice = KamataEngine::Audio::GetInstance()->PlayWave(
            handle, false, entry.volume * kMasterVolume * volumeScale);

        // 重ねて鳴らした音も、あとで止められるよう、直近 kMaxVoices 個を覚えておく
        Voice &slot = state.voices[state.next];
        state.next = (state.next + 1) % kMaxVoices;
        slot.voice = voice;
        slot.time = now;
        slot.used = true;

        state.lastPlayed = slot;
    }

    // 鳴っている途中なら、すべて止める(スキップ・シーン切り替えで、鳴り残らないように)
    static void Stop(Se se) {
        State &state = GetState(se);
        const Clock::time_point now = Clock::now();
        const float duration = GetEntry(se).duration;

        for (Voice &slot : state.voices) {
            if (!slot.used) {
                continue;
            }
            slot.used = false;

            // 鳴り終わった後の音を止めようとしないよう、長さの範囲内だけ止める
            if (Seconds(now - slot.time) < duration) {
                KamataEngine::Audio::GetInstance()->StopWave(slot.voice);
            }
        }
    }

private:
    using Clock = std::chrono::steady_clock;

    // SE 全体の音量(0〜1)
    static constexpr float kMasterVolume = 1.0f;

    // 同じ SE を重ねて鳴らしたとき、止められるように覚えておく数
    static constexpr size_t kMaxVoices = 4;

    struct Entry {
        const char *file;     // Resources からの相対パス
        float volume;         // この SE の音量(0〜1)
        float minInterval;    // 同じ SE を鳴らす最短の間隔(秒)。0 なら制限しない
        float duration;       // 音の長さ(秒)。Stop() が、鳴り終わった音を止めないために使う
    };

    struct Voice {
        uint32_t voice = 0;
        Clock::time_point time{};
        bool used = false;
    };

    struct State {
        Voice voices[kMaxVoices];
        size_t next = 0;
        Voice lastPlayed; // 最後に鳴らした音(minInterval の判定用。Stop しても残る)
    };

    static float Seconds(Clock::duration duration) {
        return std::chrono::duration<float>(duration).count();
    }

    // ---- 調整用の表(Se の並びと同じ順) ----
    static const Entry &GetEntry(Se se) {
        static const Entry kTable[] = {
            { "audios/se_boss_damage.mp3",    1.6f, 0.08f, 1.07f }, // kBossDamage
            { "audios/se_boss_laser.mp3",     1.7f, 0.00f, 0.94f }, // kBossLaser
            { "audios/se_boss_roar.mp3",      1.0f, 0.00f, 3.47f }, // kBossRoar
            { "audios/se_boss_shot.mp3",      1.4f, 0.05f, 1.07f }, // kBossShot
            { "audios/se_menu_decide.mp3",    1.8f, 0.00f, 1.10f }, // kMenuDecide
            { "audios/se_menu_select.mp3",    1.6f, 0.00f, 1.12f }, // kMenuSelect
            { "audios/se_player_damage.mp3",  1.9f, 0.00f, 0.65f }, // kPlayerDamage
            { "audios/se_player_shot.mp3",    1.35f, 0.00f, 0.84f }, // kPlayerShot
            { "audios/se_target_rock.mp3",    1.7f, 0.00f, 1.12f }, // kTargetLock
            { "audios/se_tutorial_clear.mp3", 1.8f, 0.00f, 3.08f }, // kTutorialClear
            { "audios/se_impact.mp3",         1.9f, 0.00f, 3.11f }, // kImpact
        };
        static_assert(sizeof(kTable) / sizeof(kTable[0]) == static_cast<size_t>(Se::kCount),
            "SE の表の数が、enum Se と合っていません");
        return kTable[static_cast<size_t>(se)];
    }

    static State &GetState(Se se) {
        static State states[static_cast<size_t>(Se::kCount)];
        return states[static_cast<size_t>(se)];
    }
};
