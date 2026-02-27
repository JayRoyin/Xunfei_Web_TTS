#ifndef XUNFEI_TTS_H
#define XUNFEI_TTS_H

#include <string>
#include <vector>
#include <functional>
#include <memory>

namespace xunfei {

/**
 * @brief TTS audio format
 */
enum class AudioFormat {
    PCM,        // raw - 未压缩的pcm
    MP3,        // lame - mp3格式
    OPUS_8K,    // opus - opus 8k
    OPUS_16K,   // opus-wb - opus 16k
    SPEEX_8K,   // speex - 讯飞定制speex 8k
    SPEEX_16K   // speex-wb - 讯飞定制speex 16k
};

/**
 * @brief TTS voice configuration
 */
struct VoiceConfig {
    std::string voice_name;      // 发音人名称，如 xiaoyan, xiaoyu 等
    int speed = 50;               // 语速 [0-100]
    int volume = 50;              // 音量 [0-100]
    int pitch = 50;               // 音高 [0-100]
    int background_sound = 0;     // 背景音 0:无 1:有
    std::string text_encoding;    // 文本编码: GB2312, GBK, BIG5, UNICODE, GB18030, UTF8
    int english_pronunciation = 0; // 英文发音方式: 0-自动 1-字母 2-按词
    int number_pronunciation = 0;   // 数字发音方式: 0-自动 1-数值 2-字符串 3-字符串优先
};

/**
 * @brief TTS response callback
 * @param audio_data Raw audio data (decoded from base64)
 * @param is_final Whether this is the final chunk
 * @param progress Synthesis progress (bytes processed)
 */
using TTSCallback = std::function<void(const std::vector<uint8_t>& audio_data, bool is_final, int progress)>;

/**
 * @brief iFlytek TTS WebAPI Client
 * 
 * This client implements the WebAPI interface for iFlytek Online TTS service.
 * Reference: https://www.xfyun.cn/doc/tts/online_tts/API.html
 */
class XunfeiTTS {
public:
    /**
     * @brief Construct TTS client
     * @param app_id Application ID from iFlytek console
     * @param api_key API Key from iFlytek console
     * @param api_secret API Secret from iFlytek console
     */
    XunfeiTTS(const std::string& app_id, 
              const std::string& api_key, 
              const std::string& api_secret);
    
    ~XunfeiTTS();

    /**
     * @brief Synthesize text to speech
     * @param text Text to synthesize (UTF-8 encoded)
     * @param config Voice configuration
     * @param format Audio format
     * @param sample_rate Audio sample rate (8000 or 16000)
     * @param callback Callback for receiving audio data
     * @return true on success, false on failure
     */
    bool synthesize(const std::string& text,
                    const VoiceConfig& config,
                    AudioFormat format,
                    int sample_rate,
                    TTSCallback callback);

    /**
     * @brief Synthesize and save to file
     * @param text Text to synthesize
     * @param config Voice configuration  
     * @param format Audio format
     * @param sample_rate Audio sample rate
     * @param output_file Output file path
     * @return true on success, false on failure
     */
    bool synthesize_to_file(const std::string& text,
                            const VoiceConfig& config,
                            AudioFormat format,
                            int sample_rate,
                            const std::string& output_file);

    /**
     * @brief Get last error message
     */
    std::string get_last_error() const { return last_error_; }

private:
    // Authentication
    std::string generate_auth_url();
    std::string generate_signature(const std::string& signature_origin);
    std::string base64_encode(const std::string& input);
    std::string base64_encode(const uint8_t* data, size_t length);
    std::string get_rfc1123_time();

    // WebSocket
    bool connect_websocket(const std::string& url);
    bool send_request(const std::string& text, 
                      const VoiceConfig& config,
                      AudioFormat format,
                      int sample_rate);
    bool receive_response(TTSCallback callback);
    void disconnect();

    // Helpers
    std::string audio_format_to_string(AudioFormat format);
    std::string get_host() const { return "tts-api.xfyun.cn"; }
    std::string get_path() const { return "/v2/tts"; }

private:
    std::string app_id_;
    std::string api_key_;
    std::string api_secret_;
    std::string last_error_;

    // WebSocket implementation using Boost.Beast
    class WebSocketImpl;
    std::unique_ptr<WebSocketImpl> ws_impl_;
};

} // namespace xunfei

#endif // XUNFEI_TTS_H
