#include <driver/i2c_master.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>
#include <esp_log.h>

#include <cmath>

#include "application.h"
#include "assets/lang_config.h"
#include "boards/common/wifi_board.h"
#include "button.h"
#include "codecs/no_audio_codec.h"
#include "config.h"
#include "hu087_display.h"
#include "mcp_server.h"

#define TAG "Hu087Board"

// The HU-087 microphone is PDM (CLK = GPIO5, DATA = GPIO6), not standard I2S.
// The factory firmware samples it at 24 kHz and only powers the amplifier
// while sound is playing.
class Hu087AudioCodec : public NoAudioCodecSimplexPdm {
private:
    Hu087Display* display_ = nullptr;
    float mic_peak_ = 0;

    // Loudness without any DC offset, 0..1 of full scale.
    static float Loudness(const int16_t* data, int samples) {
        if (samples <= 0) return 0;
        float sum = 0, squares = 0;
        for (int i = 0; i < samples; i++) {
            float v = data[i] / 32768.0f;
            sum += v;
            squares += v * v;
        }
        float mean = sum / samples;
        float variance = squares / samples - mean * mean;
        return variance > 0 ? std::sqrt(variance) : 0;
    }

protected:
    int Write(const int16_t* data, int samples) override {
        if (display_ != nullptr) {
            float level = Loudness(data, samples) / 0.18f;
            display_->ReportSpeakerLevel(level > 1 ? 1 : level);
        }
        return NoAudioCodecSimplexPdm::Write(data, samples);
    }

public:
    void SetDisplay(Hu087Display* display) { display_ = display; }

    int Read(int16_t* dest, int samples) override {
        int count = NoAudioCodecSimplexPdm::Read(dest, samples);
        if (display_ != nullptr && count > 0) {
            // Scale against the loudest recent sound, so quiet voices still move the bars.
            float loudness = Loudness(dest, count);
            mic_peak_ = loudness > mic_peak_ ? loudness : mic_peak_ * 0.995f;
            float range = mic_peak_ > 0.02f ? mic_peak_ : 0.02f;
            display_->ReportMicLevel(loudness / range);
        }
        return count;
    }

    Hu087AudioCodec()
        : NoAudioCodecSimplexPdm(24000, AUDIO_OUTPUT_SAMPLE_RATE, AUDIO_I2S_SPK_GPIO_BCLK,
                                 AUDIO_I2S_SPK_GPIO_LRCK, AUDIO_I2S_SPK_GPIO_DOUT,
                                 I2S_STD_SLOT_RIGHT, AUDIO_I2S_MIC_GPIO_SCK,
                                 AUDIO_I2S_MIC_GPIO_DIN) {}

    virtual void EnableOutput(bool enable) override {
        if (!enable) {
            gpio_set_level(AUDIO_I2S_SPK_GPIO_CTLR, 0);
        }
        NoAudioCodecSimplexPdm::EnableOutput(enable);
        if (enable) {
            gpio_set_level(AUDIO_I2S_SPK_GPIO_CTLR, 1);
        }
    }
};

class Hu087Board : public WifiBoard {
    private:
    i2c_master_bus_handle_t display_i2c_bus_;
    esp_lcd_panel_io_handle_t panel_io_ = nullptr;
    esp_lcd_panel_handle_t panel_ = nullptr;
    Display* display_ = nullptr;
    Hu087Display* watch_ = nullptr;  // same object as display_, null if the screen failed
    Button touch_button_;

    void InitializeDisplayI2c() {
        i2c_master_bus_config_t bus_config = {
            .i2c_port = (i2c_port_t)0,
            .sda_io_num = DISPLAY_SDA_PIN,
            .scl_io_num = DISPLAY_SCL_PIN,
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .glitch_ignore_cnt = 7,
            .intr_priority = 0,
            .trans_queue_depth = 0,
            .flags =
                {
                    .enable_internal_pullup = 1,
                },
        };
        ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &display_i2c_bus_));
    }

    void InitializeSsd1306Display() {
        // SSD1306 config
        esp_lcd_panel_io_i2c_config_t io_config = {
            .dev_addr = 0x3C,
            .scl_speed_hz = 400 * 1000,
            .control_phase_bytes = 1,
            .dc_bit_offset = 6,
            .lcd_cmd_bits = 8,
            .lcd_param_bits = 8,
            .on_color_trans_done = nullptr,
            .user_ctx = nullptr,
            .flags =
                {
                    .dc_low_on_data = 0,
                    .disable_control_phase = 0,
                },
        };

        ESP_ERROR_CHECK(
            esp_lcd_new_panel_io_i2c(display_i2c_bus_, &io_config, &panel_io_));

        ESP_LOGI(TAG, "Install SSD1306 driver");
        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.reset_gpio_num = GPIO_NUM_NC;
        panel_config.bits_per_pixel = 1;

        esp_lcd_panel_ssd1306_config_t ssd1306_config = {
            .height = static_cast<uint8_t>(DISPLAY_HEIGHT),
        };
        panel_config.vendor_config = &ssd1306_config;

        ESP_ERROR_CHECK(
            esp_lcd_new_panel_ssd1306(panel_io_, &panel_config, &panel_));
        ESP_LOGI(TAG, "SSD1306 driver installed");

        // Reset the display
        ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_));
        if (esp_lcd_panel_init(panel_) != ESP_OK) {
            ESP_LOGE(TAG, "Failed to initialize display");
            display_ = new NoDisplay();
            return;
        }

        // Set the display to on
        ESP_LOGI(TAG, "Turning display on");
        ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_, true));

        ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel_, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y));
        watch_ = new Hu087Display(panel_);
        display_ = watch_;
    }

    void initializeAmpCtrl() {
        gpio_config_t io_conf = {
            .pin_bit_mask = (1ULL << AUDIO_I2S_SPK_GPIO_CTLR),  // Amplifier enable
            .mode = GPIO_MODE_OUTPUT,                           // Set as output
            .pull_up_en = GPIO_PULLUP_DISABLE,                  // Disable pull-up
            .pull_down_en = GPIO_PULLDOWN_DISABLE,              // Disable pull-down
            .intr_type = GPIO_INTR_DISABLE  // Disable interrupts
        };
        gpio_config(&io_conf);
        gpio_set_level(AUDIO_I2S_SPK_GPIO_CTLR, 0);  // Off until audio plays
    };

    void InitializeButtons() {
        touch_button_.OnClick([this]() {
            auto& app = Application::GetInstance();
            if (app.GetDeviceState() == kDeviceStateStarting) {
                EnterWifiConfigMode();
                return;
            }
            if (watch_ != nullptr && app.GetDeviceState() == kDeviceStateSpeaking) {
                watch_->React(FACE_EMO_SURPRISED, 600);  // interrupted mid-sentence
            }
            app.ToggleChatState();
        });

        // Press twice to go to the next clock theme.
        touch_button_.OnDoubleClick([this]() {
            if (watch_ != nullptr) {
                watch_->ChangeTheme((watch_->theme() + 1) % hu087::kThemeCount);
            }
        });

        touch_button_.OnLongPress([this]() {
            auto codec = GetAudioCodec();
            auto volume = codec->output_volume() + 10;
            if (volume > 100) {
                volume = 100;
            }  // Need to implement logic to lower volume
            codec->SetOutputVolume(volume);
            GetDisplay()->ShowNotification(Lang::Strings::VOLUME +
                                           std::to_string(volume));
        });
    }

    // Voice commands: the assistant calls these when asked about themes.
    void InitializeThemeTools() {
        if (watch_ == nullptr) return;
        auto& mcp = McpServer::GetInstance();

        mcp.AddTool(
            "self.watch_face.list",
            "List the clock themes (watch faces) of this watch and which one is showing. "
            "Use when the user asks to list or name their themes.",
            PropertyList(), [this](const PropertyList&) -> ReturnValue {
                std::string text = "Current theme: ";
                text += hu087::ThemeName(watch_->theme());
                text += ". All themes: ";
                for (int i = 0; i < hu087::kThemeCount; i++) {
                    if (i > 0) text += ", ";
                    text += std::to_string(i + 1) + " " + hu087::ThemeName(i);
                }
                text += ". The default is Main with stars.";
                return text;
            });

        mcp.AddTool("self.watch_face.set",
                    "Change the clock theme (watch face). 'name' is a theme name or its number "
                    "from self.watch_face.list.",
                    PropertyList({Property("name", kPropertyTypeString)}),
                    [this](const PropertyList& properties) -> ToolResult {
                        int theme = hu087::FindTheme(properties["name"].value<std::string>());
                        if (theme < 0) {
                            return std::unexpected(
                                std::string("Unknown theme. Call self.watch_face.list."));
                        }
                        watch_->ChangeTheme(theme);
                        return std::string("Theme is now ") + hu087::ThemeName(theme);
                    });

        mcp.AddTool("self.watch_face.next", "Switch to the next clock theme (watch face).",
                    PropertyList(), [this](const PropertyList&) -> ReturnValue {
                        int theme = (watch_->theme() + 1) % hu087::kThemeCount;
                        watch_->ChangeTheme(theme);
                        return std::string("Theme is now ") + hu087::ThemeName(theme);
                    });

        mcp.AddTool("self.watch_face.reset",
                    "Reset the clock theme (watch face) to the default, Main with stars.",
                    PropertyList(), [this](const PropertyList&) -> ReturnValue {
                        watch_->ChangeTheme(0);
                        return std::string("Theme reset to Main with stars");
                    });
    }

 public:
    // 350 ms between presses makes a double press easy to hit.
    Hu087Board() : touch_button_(TOUCH_BUTTON_GPIO, false, 0, 350) {
        InitializeDisplayI2c();
        InitializeSsd1306Display();
        InitializeButtons();
        initializeAmpCtrl();
        InitializeThemeTools();
    }

    virtual AudioCodec* GetAudioCodec() override {
        static Hu087AudioCodec audio_codec;
        audio_codec.SetDisplay(watch_);
        return &audio_codec;
    }

    virtual Display* GetDisplay() override { return display_; }
};

DECLARE_BOARD(Hu087Board);
