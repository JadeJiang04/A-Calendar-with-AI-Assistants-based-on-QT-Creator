#include <iostream>
#include <fstream>
#include <filesystem>
#include <thread>
#include <chrono>
#include <string>
#include <vector>
#include <map>
#include <curl/curl.h>
#include <json.hpp>
#include <sys/inotify.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <errno.h>

using json = nlohmann::json;

// 命名空间别名
namespace fs = std::filesystem;

// 全局变量
std::string access_token;

// 回调函数，用于处理libcurl接收到的数据
size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp)
{
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

// 获取百度AI的access_token
std::string get_access_token()
{
    std::string API_KEY = "wu4sOwq9ih9o2hQGJExo1VLY"; // 替换为您的API Key
    std::string SECRET_KEY = "xtRLtoNUlqHo5pwQBX35Kf34r8BxW0m4"; // 替换为您的Secret Key

    CURL* curl;
    CURLcode res;
    std::string readBuffer;

    curl = curl_easy_init();
    if(curl) {
        std::string url = "https://aip.baidubce.com/oauth/2.0/token";
        std::string postFields = "grant_type=client_credentials&client_id=" + API_KEY + "&client_secret=" + SECRET_KEY;

        struct curl_slist *headers = NULL;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        headers = curl_slist_append(headers, "Accept: application/json");

        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postFields.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);

        res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);

        if(res != CURLE_OK) {
            throw std::runtime_error("curl_easy_perform() failed: " + std::string(curl_easy_strerror(res)));
        }

        json response = json::parse(readBuffer);
        if(response.contains("access_token")) {
            return response["access_token"];
        } else {
            throw std::runtime_error("获取access_token失败，请检查API Key和Secret Key是否正确。");
        }
    }
    throw std::runtime_error("curl_easy_init() failed.");
}

// 概括事件
std::string summarize_events(const std::string& text, const std::string& access_token)
{
    CURL* curl;
    CURLcode res;
    std::string readBuffer;

    curl = curl_easy_init();
    if(curl) {
        std::string url = "https://aip.baidubce.com/rpc/2.0/ai_custom/v1/wenxinworkshop/chat/ernie-speed-128k?access_token=" + access_token;

        json payload = {
            {"messages", {
                {
                    {"role", "user"},
                    {"content", "请概括以下文本中的每个事件，并按时间、地点、主要内容的形式输出:\n" + text}
                }
            }},
            {"stream", false},
            {"temperature", 0.9},
            {"top_p", 0.7},
            {"penalty_score", 1},
            {"system", "旅行家"},
            {"max_output_tokens", 4096},
            {"frequency_penalty", 0.1},
            {"presence_penalty", 0.0}
        };

        std::string postFields = payload.dump();

        struct curl_slist *headers = NULL;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postFields.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);

        res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);

        if(res != CURLE_OK) {
            throw std::runtime_error("curl_easy_perform() failed: " + std::string(curl_easy_strerror(res)));
        }

        json response = json::parse(readBuffer);
        if(response.contains("result")) {
            return response["result"];
        } else {
            throw std::runtime_error("API调用失败或结果格式不正确。");
        }
    }
    throw std::runtime_error("curl_easy_init() failed.");
}

// 处理文件事件
class TxtHandler : public FileSystemEventHandler {
public:
    TxtHandler(const std::string& input_folder, const std::string& output_folder, const std::string& access_token)
        : input_folder(input_folder), output_folder(output_folder), access_token(access_token) {}

    void on_created(const FileSystemEvent& event) override {
        if(!event.is_directory() && event.path().extension() == ".txt") {
            std::cout << "检测到新文件: " << event.path() << std::endl;
            try {
                // 读取文件内容
                std::ifstream file(event.path(), std::ios::in | std::ios::binary);
                std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
                file.close();

                // 调用概括函数
                std::string summary = summarize_events(content, access_token);

                // 生成输出文件路径
                std::string base_name = event.path().filename().string();
                std::string output_file = (fs::path(output_folder) / ("summarized_" + base_name)).string();

                // 保存结果
                std::ofstream outfile(output_file, std::ios::out | std::ios::binary);
                outfile << summary;
                outfile.close();

                std::cout << "整理后的文件已保存到: " << output_file << std::endl;
            }
            catch(const std::exception& e) {
                std::cerr << "处理文件 " << event.path() << " 时出错: " << e.what() << std::endl;
            }
        }
    }

private:
    std::string input_folder;
    std::string output_folder;
};

// 监控文件夹
void monitor_folder(const std::string& input_folder, const std::string& output_folder, const std::string& access_token)
{
    int fd;
    int wd;
    char buffer[4096];

    fd = inotify_init();
    if(fd < 0) {
        throw std::runtime_error("inotify_init() failed.");
    }

    wd = inotify_add_watch(fd, input_folder.c_str(), IN_CREATE | IN_MOVED_TO);
    if(wd < 0) {
        close(fd);
        throw std::runtime_error("inotify_add_watch() failed.");
    }

    std::cout << "开始监控文件夹: " << input_folder << std::endl;

    while(true) {
        ssize_t length = read(fd, buffer, sizeof(buffer));
        if(length < 0) {
            if(errno == EINTR)
                continue;
            else
                throw std::runtime_error("read() failed.");
        }

        ssize_t i = 0;
        while(i < length) {
            struct inotify_event* event = (struct inotify_event*) &buffer[i];
            if(event->len > 0) {
                if(event->mask & (IN_CREATE | IN_MOVED_TO)) {
                    std::string file_path = fs::path(input_folder) / event->name;
                    std::cout << "New file detected: " << file_path << std::endl;
                    // 触发事件处理
                    TxtHandler handler(input_folder, output_folder, access_token);
                    handler.on_created(FileSystemEvent(event->wd, file_path, false, false));
                }
            }
            i += sizeof(struct inotify_event) + event->len;
        }
    }

    inotify_rm_watch(fd, wd);
    close(fd);
}

// 主函数
int main()
{
    // 用户输入监控的输入文件夹路径
    std::string input_folder;
    std::cout << "请输入要监控的输入文件夹路径（例如：/path/to/input_folder）：";
    std::cin >> input_folder;

    // 用户输入保存整理后文件的输出文件夹路径
    std::string output_folder;
    std::cout << "请输入保存整理后文件的输出文件夹路径（例如：/path/to/output_folder）：";
    std::cin >> output_folder;

    // 确保输出文件夹存在
    if(!fs::exists(output_folder)) {
        fs::create_directory(output_folder);
        std::cout << "已创建输出文件夹: " << output_folder << std::endl;
    }

    // 获取access_token
    try {
        access_token = get_access_token();
    }
    catch(const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }

    // 开始监控文件夹
    try {
        monitor_folder(input_folder, output_folder, access_token);
    }
    catch(const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }

    return 0;
}
