#include "xunfei_tts.h"
#include <openssl/hmac.h>
#include <openssl/sha.h>
#include <openssl/bio.h>
#include <openssl/buffer.h>
#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/beast/websocket/ssl.hpp>
#include <boost/asio/connect.hpp>
#include <boost/asio/ssl.hpp>
#include <nlohmann/json.hpp>
#include <iostream>
#include <sstream>
#include <fstream>
#include <thread>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <algorithm>
#include <cctype>

namespace xunfei {

std::string url_encode(const std::string& value) {
    std::ostringstream escaped;
    escaped.fill('0');
    escaped << std::hex;
    for (char c : value) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            escaped << c;
        } else {
            escaped << '%' << std::setw(2) << int((unsigned char)c);
        }
    }
    return escaped.str();
}

class XunfeiTTS::WebSocketImpl {
public:
    using tcp = boost::asio::ip::tcp;
    using ssl_context = boost::asio::ssl::context;
    using ssl_stream = boost::asio::ssl::stream<tcp::socket>;
    using ws_stream = boost::beast::websocket::stream<ssl_stream>;

    WebSocketImpl() : ioc_(1), ssl_ctx_(boost::asio::ssl::context::tlsv12_client), ws_(ioc_, ssl_ctx_) {
        ssl_ctx_.set_verify_mode(boost::asio::ssl::verify_none);
    }

    bool connect(const std::string& host, const std::string& port, const std::string& target) {
        try {
            tcp::resolver resolver(ioc_);
            auto results = resolver.resolve(host, port);
            boost::asio::connect(ws_.next_layer().next_layer(), results.begin(), results.end());

            if (!SSL_set_tlsext_host_name(ws_.next_layer().native_handle(), host.c_str())) {
                last_error_ = "Failed to set SNI hostname";
                return false;
            }

            ws_.next_layer().handshake(boost::asio::ssl::stream_base::client);

            ws_.set_option(boost::beast::websocket::stream_base::decorator(
                [&host](boost::beast::websocket::request_type& req) {
                    req.set(boost::beast::http::field::user_agent, "Xunfei-TTS-CPP/1.0");
                    req.set(boost::beast::http::field::host, host);
                }));

            ws_.handshake(host, target);
            return true;
        } catch (std::exception& e) {
            last_error_ = e.what();
            return false;
        }
    }

    bool send(const std::string& data) {
        try {
            ws_.write(boost::asio::buffer(data));
            return true;
        } catch (std::exception& e) {
            last_error_ = e.what();
            return false;
        }
    }

    bool receive(std::string& data) {
        try {
            boost::beast::flat_buffer buffer;
            ws_.read(buffer);
            data = boost::beast::buffers_to_string(buffer.data());
            return true;
        } catch (boost::beast::system_error& e) {
            if (e.code() == boost::beast::websocket::error::closed) {
                return false;
            }
            last_error_ = e.what();
            return false;
        } catch (std::exception& e) {
            last_error_ = e.what();
            return false;
        }
    }

    void close() {
        try {
            ws_.close(boost::beast::websocket::close_code::normal);
        } catch (...) {}
    }

    std::string last_error_;
    boost::asio::io_context ioc_;
    boost::asio::ssl::context ssl_ctx_;
    ws_stream ws_;
};

std::string XunfeiTTS::base64_encode(const std::string& input) {
    return base64_encode(reinterpret_cast<const uint8_t*>(input.data()), input.length());
}

std::string XunfeiTTS::base64_encode(const uint8_t* data, size_t length) {
    BIO* bio = nullptr;
    BIO* b64 = nullptr;
    BUF_MEM* buffer_ptr = nullptr;

    b64 = BIO_new(BIO_f_base64());
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
    bio = BIO_new(BIO_s_mem());
    bio = BIO_push(b64, bio);

    BIO_write(bio, data, static_cast<int>(length));
    BIO_flush(bio);
    BIO_get_mem_ptr(bio, &buffer_ptr);
    std::string result(buffer_ptr->data, buffer_ptr->length);
    BIO_free_all(bio);
    return result;
}

std::string XunfeiTTS::get_rfc1123_time() {
    auto now = std::chrono::system_clock::now();
    std::time_t time = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buf;
    gmtime_r(&time, &tm_buf);
    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%a, %d %b %Y %H:%M:%S GMT");
    return oss.str();
}

std::string XunfeiTTS::generate_signature(const std::string& signature_origin) {
    unsigned char hmac[SHA256_DIGEST_LENGTH];
    unsigned int hmac_len = SHA256_DIGEST_LENGTH;
    HMAC(EVP_sha256(), api_secret_.data(), static_cast<int>(api_secret_.length()),
         reinterpret_cast<const unsigned char*>(signature_origin.data()), signature_origin.length(),
         hmac, &hmac_len);
    return base64_encode(hmac, hmac_len);
}

std::string XunfeiTTS::generate_auth_url() {
    std::string host = get_host();
    std::string date = get_rfc1123_time();
    std::string path = get_path();
    std::string signature_origin = "host: " + host + "\ndate: " + date + "\nGET " + path + " HTTP/1.1";
    std::string signature = generate_signature(signature_origin);
    std::string auth_origin = "api_key=\"" + api_key_ + "\", algorithm=\"hmac-sha256\", headers=\"host date request-line\", signature=\"" + signature + "\"";
    std::string authorization = base64_encode(auth_origin);
    std::string url = "wss://" + host + path + 
                      "?authorization=" + url_encode(authorization) + 
                      "&host=" + url_encode(host) + 
                      "&date=" + url_encode(date);
    return url;
}

std::string XunfeiTTS::audio_format_to_string(AudioFormat format) {
    switch (format) {
        case AudioFormat::PCM: return "raw";
        case AudioFormat::MP3: return "lame";
        case AudioFormat::OPUS_8K: return "opus";
        case AudioFormat::OPUS_16K: return "opus-wb";
        case AudioFormat::SPEEX_8K: return "speex-wb";
        case AudioFormat::SPEEX_16K: return "speex-wb";
        default: return "raw";
    }
}

XunfeiTTS::XunfeiTTS(const std::string& app_id, const std::string& api_key, const std::string& api_secret)
    : app_id_(app_id), api_key_(api_key), api_secret_(api_secret) {}

XunfeiTTS::~XunfeiTTS() { disconnect(); }

bool XunfeiTTS::connect_websocket(const std::string& url) {
    try {
        std::string host = get_host();
        std::string path = get_path();
        size_t query_pos = url.find('?');
        std::string target = path;
        if (query_pos != std::string::npos) {
            target = url.substr(query_pos);
        }
        
        // Debug output
        std::cerr << "DEBUG: host=" << host << ", target len=" << target.length() << std::endl;
        
        ws_impl_ = std::make_unique<WebSocketImpl>();
        if (!ws_impl_->connect(host, "443", target)) {
            last_error_ = "Failed to connect: " + ws_impl_->last_error_;
            return false;
        }
        return true;
    } catch (std::exception& e) {
        last_error_ = std::string("Connection error: ") + e.what();
        return false;
    }
}

bool XunfeiTTS::send_request(const std::string& text, const VoiceConfig& config, AudioFormat format, int sample_rate) {
    try {
        nlohmann::json request;
        request["common"]["app_id"] = app_id_;
        request["business"]["aue"] = audio_format_to_string(format);
        if (format == AudioFormat::MP3) request["business"]["sfl"] = 1;
        request["business"]["auf"] = (sample_rate == 8000) ? "audio/L16;rate=8000" : "audio/L16;rate=16000";
        request["business"]["vcn"] = config.voice_name;
        request["business"]["speed"] = config.speed;
        request["business"]["volume"] = config.volume;
        request["business"]["pitch"] = config.pitch;
        request["business"]["bgs"] = config.background_sound;
        if (!config.text_encoding.empty()) request["business"]["tte"] = config.text_encoding;
        request["business"]["reg"] = std::to_string(config.english_pronunciation);
        request["business"]["rdn"] = std::to_string(config.number_pronunciation);
        std::string text_base64 = base64_encode(text);
        request["data"]["status"] = 2;
        request["data"]["text"] = text_base64;
        std::string request_str = request.dump();
        return ws_impl_->send(request_str);
    } catch (std::exception& e) {
        last_error_ = std::string("Request error: ") + e.what();
        return false;
    }
}

bool XunfeiTTS::receive_response(TTSCallback callback) {
    try {
        while (true) {
            std::string response;
            if (!ws_impl_->receive(response)) break;
            if (response.empty()) continue;

            auto json_resp = nlohmann::json::parse(response);
            if (json_resp.contains("code") && json_resp["code"] != 0) {
                int error_code = json_resp["code"].get<int>();
                std::string error_msg = json_resp.value("message", "Unknown error");
                last_error_ = "Error " + std::to_string(error_code) + ": " + error_msg;
                return false;
            }

            if (json_resp.contains("data") && !json_resp["data"].is_null()) {
                auto& data = json_resp["data"];
                if (data.contains("audio") && !data["audio"].is_null()) {
                    std::string audio_base64 = data["audio"].get<std::string>();
                    BIO* bio = BIO_new_mem_buf(audio_base64.data(), static_cast<int>(audio_base64.length()));
                    BIO* b64 = BIO_new(BIO_f_base64());
                    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
                    bio = BIO_push(b64, bio);
                    std::vector<uint8_t> audio_data;
                    char buffer[4096];
                    int read_len;
                    while ((read_len = BIO_read(bio, buffer, sizeof(buffer))) > 0) {
                        audio_data.insert(audio_data.end(), buffer, buffer + read_len);
                    }
                    BIO_free_all(bio);
                    int status = data.value("status", 1);
                    int progress = std::stoi(data.value("ced", "0"));
                    callback(audio_data, status == 2, progress);
                    if (status == 2) break;
                }
            }
        }
        return true;
    } catch (std::exception& e) {
        last_error_ = std::string("Response error: ") + e.what();
        return false;
    }
}

void XunfeiTTS::disconnect() {
    if (ws_impl_) {
        ws_impl_->close();
        ws_impl_.reset();
    }
}

bool XunfeiTTS::synthesize(const std::string& text, const VoiceConfig& config, AudioFormat format, int sample_rate, TTSCallback callback) {
    std::string auth_url = generate_auth_url();
    if (!connect_websocket(auth_url)) return false;
    if (!send_request(text, config, format, sample_rate)) { disconnect(); return false; }
    bool success = receive_response(callback);
    disconnect();
    return success;
}

bool XunfeiTTS::synthesize_to_file(const std::string& text, const VoiceConfig& config, AudioFormat format, int sample_rate, const std::string& output_file) {
    std::vector<uint8_t> all_audio;
    auto callback = [&all_audio](const std::vector<uint8_t>& audio_data, bool is_final, int progress) {
        (void)is_final; (void)progress;
        all_audio.insert(all_audio.end(), audio_data.begin(), audio_data.end());
    };
    bool success = synthesize(text, config, format, sample_rate, callback);
    if (success && !all_audio.empty()) {
        std::ofstream out_file(output_file, std::ios::binary);
        if (out_file.is_open()) {
            out_file.write(reinterpret_cast<const char*>(all_audio.data()), all_audio.size());
            out_file.close();
            return true;
        } else {
            last_error_ = "Failed to open output file: " + output_file;
            return false;
        }
    }
    return success;
}

}
