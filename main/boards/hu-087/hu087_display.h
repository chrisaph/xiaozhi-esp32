// Display for the HU-087: draws straight to the SSD1306 (no LVGL).
#pragma once
#include <esp_lcd_panel_ops.h>

#include <atomic>
#include <cstdint>
#include <mutex>

#include "display/display.h"
#include "hu087_screen.h"

class Hu087Display : public Display {
public:
    explicit Hu087Display(esp_lcd_panel_handle_t panel);

    void SetStatus(const char* status) override;
    void ShowNotification(const char* notification, int duration_ms = 3000) override;
    void ShowNotification(const std::string& notification, int duration_ms = 3000) override;
    bool SetEmotion(const char* emotion) override;
    void SetChatMessage(const char* role, const char* content) override;
    void ClearChatMessages() override;
    void UpdateStatusBar(bool update_all = false) override {}
    void SetPowerSaveMode(bool on) override {}
    bool IsMonochrome() const override { return true; }

    int theme();
    // Switches theme, remembers it, and shows it for a few seconds.
    void ChangeTheme(int theme);
    void React(face_emotion_t emotion, uint32_t duration_ms);

    // Fed by the audio codec so the face can follow the voices.
    void ReportMicLevel(float level);
    void ReportSpeakerLevel(float level);

private:
    struct Level {
        std::atomic<float> value{0};
        std::atomic<uint32_t> at{0};
    };

    bool Lock(int timeout_ms = 0) override { return true; }
    void Unlock() override {}

    static void TaskEntry(void* arg);
    void Run();

    esp_lcd_panel_handle_t panel_;
    std::mutex mutex_;
    hu087::Screen screen_;
    hu087::Canvas canvas_;
    uint8_t pages_[1024] = {};
    uint8_t shown_[1024] = {};
    Level mic_, speaker_;
};
