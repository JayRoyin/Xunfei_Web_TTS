/**
 * @file main.cpp
 * @brief iFlytek TTS WebAPI C++ - Interactive TTS Program
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <csignal>
#include <cstdlib>
#include <yaml-cpp/yaml.h>

bool g_running = true;

void signal_handler(int signal) {
    (void)signal;
    std::cout << "\n收到退出信号，正在关闭..." << std::endl;
    g_running = false;
}

struct TTSConfig {
    std::string app_id;
    std::string api_key;
    std::string api_secret;
    std::string voice_name;
    int speed = 50;
    int volume = 50;
    int pitch = 50;
    int background_sound = 0;
    std::string text_encoding;
    int english_pronunciation = 0;
    int number_pronunciation = 0;
    std::string audio_format;
    int sample_rate = 16000;
    bool auto_play = true;
    std::string play_command;
};

TTSConfig load_config(const std::string& config_file) {
    TTSConfig config;
    try {
        YAML::Node yaml = YAML::LoadFile(config_file);
        config.app_id = yaml["app_id"].as<std::string>();
        config.api_key = yaml["api_key"].as<std::string>();
        config.api_secret = yaml["api_secret"].as<std::string>();
        if (yaml["tts"]) {
            config.voice_name = yaml["tts"]["voice_name"].as<std::string>();
            config.speed = yaml["tts"]["speed"].as<int>();
            config.volume = yaml["tts"]["volume"].as<int>();
            config.pitch = yaml["tts"]["pitch"].as<int>();
            config.background_sound = yaml["tts"]["background_sound"].as<int>();
            config.text_encoding = yaml["tts"]["text_encoding"].as<std::string>();
            config.english_pronunciation = yaml["tts"]["english_pronunciation"].as<int>();
            config.number_pronunciation = yaml["tts"]["number_pronunciation"].as<int>();
        }
        if (yaml["audio"]) {
            config.audio_format = yaml["audio"]["format"].as<std::string>();
            config.sample_rate = yaml["audio"]["sample_rate"].as<int>();
        }
        if (yaml["playback"]) {
            config.auto_play = yaml["playback"]["auto_play"].as<bool>();
            config.play_command = yaml["playback"]["play_command"].as<std::string>();
        }
    } catch (const std::exception& e) {
        std::cerr << "加载配置文件失败: " << e.what() << std::endl;
    }
    return config;
}

std::string format_to_string(const std::string& format) {
    if (format == "mp3") return "lame";
    if (format == "opus") return "opus";
    if (format == "opus-wb") return "opus-wb";
    return "raw";
}

void play_audio(const std::string& filename, const std::string& play_command) {
    if (play_command.empty()) {
        std::cerr << "未配置播放命令" << std::endl;
        return;
    }
    FILE* pipe = popen(play_command.c_str(), "w");
    if (!pipe) {
        std::cerr << "无法打开播放管道" << std::endl;
        return;
    }
    std::ifstream file(filename, std::ios::binary);
    char buffer[4096];
    while (file.good()) {
        file.read(buffer, sizeof(buffer));
        fwrite(buffer, 1, file.gcount(), pipe);
    }
    pclose(pipe);
    std::cout << "播放完成" << std::endl;
}

bool synthesize_with_python(const TTSConfig& config, const std::string& text, const std::string& output_file) {
    // Write text to temp file to avoid encoding issues with Chinese characters
    std::string text_file = "/home/qstdc/Royin_Project/tools/Xunfei_Web_TTS/tts_input.txt";
    std::ofstream text_out(text_file);
    text_out << text;
    text_out.close();
    
    std::string helper_path = "/home/qstdc/Royin_Project/tools/Xunfei_Web_TTS/tts_helper.py";
    std::string cmd = "python3 " + helper_path;
    cmd += " --textfile " + text_file;
    cmd += " --appid " + config.app_id;
    cmd += " --apikey " + config.api_key;
    cmd += " --apisecret " + config.api_secret;
    cmd += " --voice " + config.voice_name;
    cmd += " --speed " + std::to_string(config.speed);
    cmd += " --volume " + std::to_string(config.volume);
    cmd += " --pitch " + std::to_string(config.pitch);
    cmd += " --format " + format_to_string(config.audio_format);
    cmd += " --rate " + std::to_string(config.sample_rate);
    cmd += " --output " + output_file;
    int result = system(cmd.c_str());
    return result == 0;
}

void print_banner() {
    std::cout << "\n╔═══════════════════════════════════════════════════╗\n";
    std::cout << "║     讯飞语音合成 (WebAPI) - 交互式TTS程序          ║\n";
    std::cout << "╚═══════════════════════════════════════════════════╝\n\n";
}

void print_help() {
    std::cout << "命令帮助:\n";
    std::cout << "  输入文本    - 合成并播放语音\n";
    std::cout << "  :voice     - 切换发音人 (如: :voice x4_yezi)\n";
    std::cout << "  :speed     - 设置语速 (如: :speed 60)\n";
    std::cout << "  :volume    - 设置音量 (如: :volume 80)\n";
    std::cout << "  :pitch     - 设置音高 (如: :pitch 50)\n";
    std::cout << "  :format    - 设置音频格式 (pcm/mp3/opus)\n";
    std::cout << "  :config    - 显示当前配置\n";
    std::cout << "  :help      - 显示帮助\n";
    std::cout << "  :quit/:q   - 退出程序\n\n";
}

void print_config(const TTSConfig& config) {
    std::cout << "当前配置:\n";
    std::cout << "  发音人: " << config.voice_name << "\n";
    std::cout << "  语速: " << config.speed << "\n";
    std::cout << "  音量: " << config.volume << "\n";
    std::cout << "  音高: " << config.pitch << "\n";
    std::cout << "  格式: " << config.audio_format << "\n";
    std::cout << "  采样率: " << config.sample_rate << " Hz\n";
    std::cout << "  播放命令: " << config.play_command << "\n\n";
}

int main(int argc, char* argv[]) {
    signal(SIGINT, signal_handler);
    
    print_banner();
    
    std::string config_file = "config.yaml";
    if (argc > 1) config_file = argv[1];
    
    std::cout << "加载配置: " << config_file << std::endl;
    TTSConfig config = load_config(config_file);
    
    if (config.app_id.empty()) {
        std::cerr << "错误: 配置加载失败或APPID为空" << std::endl;
        return 1;
    }
    
    std::cout << "配置加载成功!" << std::endl;
    print_config(config);
    print_help();
    
    std::string input;
    while (g_running) {
        std::cout << "\n请输入要合成的文本> ";
        std::getline(std::cin, input);
        
        if (input == ":q" || input == ":quit" || input == "quit" || input == "exit") {
            std::cout << "再见!" << std::endl;
            break;
        }
        
        if (input.empty()) continue;
        
        if (input[0] == ':') {
            std::istringstream iss(input);
            std::string cmd;
            iss >> cmd;
            
            if (cmd == ":help") print_help();
            else if (cmd == ":config") print_config(config);
            else if (cmd == ":voice") { iss >> config.voice_name; std::cout << "发音人已设置为: " << config.voice_name << std::endl; }
            else if (cmd == ":speed") { iss >> config.speed; std::cout << "语速已设置为: " << config.speed << std::endl; }
            else if (cmd == ":volume") { iss >> config.volume; std::cout << "音量已设置为: " << config.volume << std::endl; }
            else if (cmd == ":pitch") { iss >> config.pitch; std::cout << "音高已设置为: " << config.pitch << std::endl; }
            else if (cmd == ":format") { iss >> config.audio_format; std::cout << "音频格式已设置为: " << config.audio_format << std::endl; }
            else std::cout << "未知命令: " << cmd << std::endl;
            continue;
        }
        
        std::cout << "正在合成: \"" << input << "\"" << std::endl;
        std::string output_file = "/home/qstdc/Royin_Project/tools/Xunfei_Web_TTS/tts_output.pcm";
        
        if (synthesize_with_python(config, input, output_file)) {
            std::cout << "合成完成!" << std::endl;
            if (config.auto_play) {
                std::cout << "正在播放..." << std::endl;
                play_audio(output_file, config.play_command);
            }
        } else {
            std::cerr << "合成失败" << std::endl;
        }
    }
    
    return 0;
}
