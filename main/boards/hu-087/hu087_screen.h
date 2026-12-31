// Decides what the watch shows: the clock, the robot face with captions, or a message.
// Plain C++ (no ESP-IDF), driven by hu087_display.h on the watch.
#pragma once
#include <cstdint>
#include <string>

#include "hu087_ui.h"
#include "robot_face.h"

namespace hu087 {

enum class Phase { kSetup, kIdle, kConnecting, kListening, kSpeaking };

struct Inputs {
    uint32_t now_ms;
    Phase phase;
    bool time_valid;
    ClockTime time;
    int wifi_bars;
    float mic_level;      // 0..1
    float speaker_level;  // 0..1
};

class Screen {
public:
    explicit Screen(uint32_t seed);

    void SetStatus(const char* status);
    void Notify(const char* text, uint32_t duration_ms, uint32_t now_ms);
    void SetEmotion(const char* name, Phase phase, uint32_t now_ms);
    void SetMessage(const char* role, const char* content, uint32_t now_ms);
    void ClearMessages();
    // With preview, the clock is shown for a moment, even during a conversation.
    void SetTheme(int theme, bool preview, uint32_t now_ms);
    int theme() const { return theme_; }
    // A short reaction, for example surprise when the button interrupts a reply.
    void React(face_emotion_t emotion, uint32_t duration_ms, uint32_t now_ms);

    void Render(Canvas& canvas, const Inputs& in);

private:
    struct Timer {
        bool on = false;
        uint32_t start = 0, duration = 0;
        void Start(uint32_t now, uint32_t ms) {
            on = true;
            start = now;
            duration = ms;
        }
        bool Active(uint32_t now) {
            if (on && now - start >= duration) on = false;
            return on;
        }
    };

    void EnterPhase(Phase phase, uint32_t now);
    void ShowFace(Canvas& canvas, face_state_t state, face_emotion_t emotion,
                  const std::string& caption, const Inputs& in);

    face_t face_;
    face_state_t face_state_ = FACE_STATE_IDLE;
    face_emotion_t face_emotion_ = FACE_EMO_NEUTRAL;
    uint32_t last_tick_ = 0;

    Phase phase_ = Phase::kSetup;
    int theme_ = 0;
    face_emotion_t emotion_ = FACE_EMO_NEUTRAL;
    face_emotion_t reaction_ = FACE_EMO_NEUTRAL;
    std::string status_, system_, caption_, notice_;
    bool caption_from_user_ = false;
    uint32_t message_at_ = 0;

    Timer notice_timer_, preview_timer_, linger_timer_, greet_timer_, react_timer_, error_timer_,
        thinking_timer_;
};

}  // namespace hu087
