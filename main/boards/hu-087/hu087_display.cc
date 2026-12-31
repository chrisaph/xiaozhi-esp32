#include "hu087_display.h"

#include <esp_err.h>
#include <esp_log.h>
#include <esp_random.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <wifi_manager.h>
#include <sys/time.h>

#include <cstring>
#include <ctime>

#include "application.h"
#include "settings.h"

#define TAG "Hu087Display"

namespace {

uint32_t NowMs() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

hu087::Phase CurrentPhase() {
    switch (Application::GetInstance().GetDeviceState()) {
        case kDeviceStateIdle:
            return hu087::Phase::kIdle;
        case kDeviceStateConnecting:
            return hu087::Phase::kConnecting;
        case kDeviceStateListening:
            return hu087::Phase::kListening;
        case kDeviceStateSpeaking:
        case kDeviceStateNotifying:
            return hu087::Phase::kSpeaking;
        default:
            return hu087::Phase::kSetup;
    }
}

int WifiBars() {
    auto& wifi = WifiManager::GetInstance();
    if (!wifi.IsConnected()) return 0;
    int rssi = wifi.GetRssi();
    return rssi >= -60 ? 3 : rssi >= -70 ? 2 : 1;
}

}  // namespace

Hu087Display::Hu087Display(esp_lcd_panel_handle_t panel) : panel_(panel), screen_(esp_random()) {
    width_ = 128;
    height_ = 64;
    Settings settings("watch", false);
    screen_.SetTheme(settings.GetInt("theme", 0), false, NowMs());
    xTaskCreate(TaskEntry, "watch_screen", 6144, this, 2, nullptr);
}

void Hu087Display::SetStatus(const char* status) {
    std::lock_guard<std::mutex> lock(mutex_);
    screen_.SetStatus(status);
}

void Hu087Display::ShowNotification(const char* notification, int duration_ms) {
    std::lock_guard<std::mutex> lock(mutex_);
    screen_.Notify(notification, duration_ms, NowMs());
}

void Hu087Display::ShowNotification(const std::string& notification, int duration_ms) {
    ShowNotification(notification.c_str(), duration_ms);
}

bool Hu087Display::SetEmotion(const char* emotion) {
    hu087::Phase phase = CurrentPhase();
    std::lock_guard<std::mutex> lock(mutex_);
    screen_.SetEmotion(emotion, phase, NowMs());
    return true;
}

void Hu087Display::SetChatMessage(const char* role, const char* content) {
    std::lock_guard<std::mutex> lock(mutex_);
    screen_.SetMessage(role, content, NowMs());
}

void Hu087Display::ClearChatMessages() {
    std::lock_guard<std::mutex> lock(mutex_);
    screen_.ClearMessages();
}

int Hu087Display::theme() {
    std::lock_guard<std::mutex> lock(mutex_);
    return screen_.theme();
}

void Hu087Display::ChangeTheme(int theme) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        screen_.SetTheme(theme, true, NowMs());
        theme = screen_.theme();
    }
    Settings settings("watch", true);
    settings.SetInt("theme", theme);
}

void Hu087Display::React(face_emotion_t emotion, uint32_t duration_ms) {
    std::lock_guard<std::mutex> lock(mutex_);
    screen_.React(emotion, duration_ms, NowMs());
}

void Hu087Display::ReportMicLevel(float level) {
    mic_.value = level;
    mic_.at = NowMs();
}

void Hu087Display::ReportSpeakerLevel(float level) {
    speaker_.value = level;
    speaker_.at = NowMs();
}

void Hu087Display::TaskEntry(void* arg) { static_cast<Hu087Display*>(arg)->Run(); }

void Hu087Display::Run() {
    bool first = true;
    int wifi_bars = 0;
    uint32_t wifi_checked = 0;
    while (true) {
        hu087::Inputs in = {};
        in.now_ms = NowMs();
        in.phase = CurrentPhase();
        // Ask the radio only once it is up, and no more than every two seconds.
        if (in.phase != hu087::Phase::kSetup && in.now_ms - wifi_checked >= 2000) {
            wifi_bars = WifiBars();
            wifi_checked = in.now_ms;
        }
        in.wifi_bars = wifi_bars;
        // A level that has not been refreshed recently means silence.
        in.mic_level = in.now_ms - mic_.at < 250 ? mic_.value.load() : 0.0f;
        in.speaker_level = in.now_ms - speaker_.at < 250 ? speaker_.value.load() : 0.0f;

        struct timeval tv;
        gettimeofday(&tv, nullptr);
        time_t seconds = tv.tv_sec;
        struct tm local;
        localtime_r(&seconds, &local);
        in.time_valid = local.tm_year + 1900 >= 2025;  // set from the server after start-up
        in.time = {in.now_ms,     local.tm_hour, local.tm_min,  local.tm_sec,
                   static_cast<int>(tv.tv_usec / 1000), local.tm_mday, local.tm_wday, local.tm_mon};

        {
            std::lock_guard<std::mutex> lock(mutex_);
            screen_.Render(canvas_, in);
        }
        hu087::ToPages(canvas_, pages_);
        if (first || std::memcmp(pages_, shown_, sizeof(pages_)) != 0) {
            std::memcpy(shown_, pages_, sizeof(pages_));
            esp_err_t err = esp_lcd_panel_draw_bitmap(panel_, 0, 0, 128, 64, shown_);
            if (err != ESP_OK) ESP_LOGW(TAG, "Screen update failed: %s", esp_err_to_name(err));
            first = err != ESP_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(40));
    }
}
