#include "hu087_screen.h"

#include <cstring>

namespace hu087 {
namespace {

bool Is(const char* name, const char* a) { return std::strcmp(name, a) == 0; }

// Emotion names sent by the Xiaozhi server.
bool MapEmotion(const char* n, face_emotion_t* out) {
    struct Entry {
        const char* name;
        face_emotion_t emotion;
    };
    static const Entry kMap[] = {
        {"neutral", FACE_EMO_NEUTRAL},     {"happy", FACE_EMO_HAPPY},
        {"laughing", FACE_EMO_LAUGH},      {"funny", FACE_EMO_LAUGH},
        {"sad", FACE_EMO_SAD},             {"crying", FACE_EMO_SAD},
        {"angry", FACE_EMO_ANGRY},         {"loving", FACE_EMO_LOVE},
        {"kissy", FACE_EMO_LOVE},          {"embarrassed", FACE_EMO_EMBARRASSED},
        {"surprised", FACE_EMO_SURPRISED}, {"shocked", FACE_EMO_SCARED},
        {"thinking", FACE_EMO_PENSIVE},    {"winking", FACE_EMO_WINK},
        {"silly", FACE_EMO_WINK},          {"cool", FACE_EMO_COOL},
        {"relaxed", FACE_EMO_TENDER},      {"delicious", FACE_EMO_HAPPY},
        {"confident", FACE_EMO_SMUG},      {"sleepy", FACE_EMO_SLEEPY},
        {"confused", FACE_EMO_DIZZY}};
    for (const Entry& e : kMap) {
        if (Is(n, e.name)) {
            *out = e.emotion;
            return true;
        }
    }
    return false;
}

bool Talking(Phase p) {
    return p == Phase::kConnecting || p == Phase::kListening || p == Phase::kSpeaking;
}

}  // namespace

Screen::Screen(uint32_t seed) { face_init(&face_, seed); }

void Screen::SetStatus(const char* status) { status_ = ToAscii(status); }

void Screen::Notify(const char* text, uint32_t duration_ms, uint32_t now_ms) {
    notice_ = ToAscii(text);
    notice_timer_.Start(now_ms, duration_ms);
    message_at_ = now_ms;
}

void Screen::SetEmotion(const char* name, Phase phase, uint32_t now_ms) {
    if (name == nullptr) return;
    if (Is(name, "cancel") || Is(name, "cloud_off") || Is(name, "warning") || Is(name, "error")) {
        error_timer_.Start(now_ms, 2000);
        return;
    }
    face_emotion_t e;
    if (!MapEmotion(name, &e)) return;
    // The app resets to neutral when a chat ends; keep the last mood while the face lingers.
    if (phase == Phase::kIdle && e == FACE_EMO_NEUTRAL) return;
    emotion_ = e;
}

void Screen::SetMessage(const char* role, const char* content, uint32_t now_ms) {
    if (role == nullptr) return;
    std::string text = ToAscii(content);
    if (Is(role, "system")) {
        system_ = text;
        if (!text.empty()) notice_timer_.on = false;
    } else if (!text.empty()) {
        caption_ = text;
        caption_from_user_ = Is(role, "user");
        // The server has understood the question and is working on the answer.
        if (caption_from_user_) thinking_timer_.Start(now_ms, 10000);
    } else {
        caption_.clear();
    }
    message_at_ = now_ms;
}

void Screen::ClearMessages() {
    system_.clear();
    caption_.clear();
}

void Screen::SetTheme(int theme, bool preview, uint32_t now_ms) {
    theme_ = theme >= 0 && theme < kThemeCount ? theme : 0;
    if (preview) {
        preview_timer_.Start(now_ms, 3000);
        notice_timer_.on = false;
    }
}

void Screen::React(face_emotion_t emotion, uint32_t duration_ms, uint32_t now_ms) {
    reaction_ = emotion;
    react_timer_.Start(now_ms, duration_ms);
}

void Screen::EnterPhase(Phase phase, uint32_t now) {
    Phase before = phase_;
    phase_ = phase;
    if (Talking(phase)) {
        linger_timer_.on = false;
        // A happy "hello" when the watch wakes up to chat.
        if (!Talking(before)) greet_timer_.Start(now, 700);
    } else if (phase == Phase::kIdle && Talking(before)) {
        linger_timer_.Start(now, 2500);
    }
    if (phase == Phase::kListening && !caption_from_user_) caption_.clear();
    if (phase != Phase::kListening) thinking_timer_.on = false;
}

void Screen::ShowFace(Canvas& canvas, face_state_t state, face_emotion_t emotion,
                      const std::string& caption, const Inputs& in) {
    if (emotion != face_emotion_) {
        face_emotion_ = emotion;
        face_set_emotion(&face_, emotion);
    }
    if (state != face_state_) {
        face_state_ = state;
        face_set_state(&face_, state);
    }
    face_set_mic_level(&face_, in.mic_level);
    face_set_speech_level(&face_, in.speaker_level);
    uint32_t elapsed = in.now_ms - last_tick_;
    last_tick_ = in.now_ms;
    face_tick(&face_, elapsed > 200 ? 0.05f : elapsed / 1000.0f);
    uint8_t fb[FACE_FB_SIZE];
    face_render(&face_, fb);
    DrawFaceScreen(canvas, fb, caption, in.now_ms - message_at_);
}

void Screen::Render(Canvas& canvas, const Inputs& in) {
    const uint32_t now = in.now_ms;
    if (in.phase != phase_) EnterPhase(in.phase, now);
    const bool error = error_timer_.Active(now);
    const bool notice = notice_timer_.Active(now);
    const uint32_t age = now - message_at_;

    if (phase_ == Phase::kSetup) {
        if (error) {
            ShowFace(canvas, FACE_STATE_ERROR, emotion_, std::string(), in);
            return;
        }
        const std::string& text = notice && !notice_.empty() ? notice_ : system_;
        DrawTextScreen(canvas, status_.empty() ? "Starting" : status_, text, age);
        return;
    }

    if (preview_timer_.Active(now) && in.time_valid) {
        DrawClock(canvas, theme_, in.time, in.wifi_bars);
        DrawBanner(canvas, ThemeName(theme_));
        return;
    }

    if (phase_ == Phase::kIdle && (error || !system_.empty())) {
        if (error)
            ShowFace(canvas, FACE_STATE_ERROR, emotion_, std::string(), in);
        else
            DrawTextScreen(canvas, status_, system_, age);
        return;
    }

    const bool linger = linger_timer_.Active(now);
    const bool reacting = react_timer_.Active(now);
    const bool greeting = greet_timer_.Active(now);
    const std::string& caption = system_.empty() ? caption_ : system_;

    if (reacting) {
        ShowFace(canvas, FACE_STATE_IDLE, reaction_, std::string(), in);
    } else if (phase_ == Phase::kSpeaking) {
        ShowFace(canvas, FACE_STATE_SPEAKING, emotion_, caption, in);
    } else if (greeting && Talking(phase_)) {
        ShowFace(canvas, FACE_STATE_IDLE, FACE_EMO_HAPPY, std::string(), in);
    } else if (phase_ == Phase::kConnecting) {
        ShowFace(canvas, FACE_STATE_THINKING, emotion_, std::string(), in);
    } else if (phase_ == Phase::kListening) {
        bool thinking = thinking_timer_.Active(now);
        ShowFace(canvas, thinking ? FACE_STATE_THINKING : FACE_STATE_LISTENING, emotion_, caption, in);
    } else if (linger) {
        ShowFace(canvas, FACE_STATE_IDLE, emotion_, std::string(), in);
    } else if (in.time_valid) {
        emotion_ = FACE_EMO_NEUTRAL;
        DrawClock(canvas, theme_, in.time, in.wifi_bars);
    } else {
        DrawTextScreen(canvas, status_, "Waiting for the time. Press the button to talk.", age);
    }
    if (notice) DrawBanner(canvas, notice_);
}

}  // namespace hu087
