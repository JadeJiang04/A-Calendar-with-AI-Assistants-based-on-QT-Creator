#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <curl/curl.h>
#include <json.hpp>
#include <sstream>
#include <QDir>

using json = nlohmann::json;

// 全局变量用于存储 libcurl 接收到的数据
std::string response_data;

// 回调函数，用于处理 libcurl 接收到的数据
size_t WriteBack(void* contents, size_t size, size_t nmemb, void* userp) {
    size_t total_size = size * nmemb;
    std::string* str = static_cast<std::string*>(userp);
    str->append(static_cast<char*>(contents), total_size);
    return total_size;
}

// 函数声明
std::string read_txt_file(const std::string& file_path);
json build_payload(const std::string& content);
std::string send_request(const std::string& url, const json& payload, const std::string& auth_token);
json parse_response(const std::string& response);
void save_functions(const std::vector<json>& functions, const std::string& file_path);

int process_ann() {
    CURL* curl;
    CURLcode res;

    // 初始化 libcurl
    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();
    if (curl) {
        // 设置文件路径和 API URL
        std::string file_path = QDir::currentPath().toStdString()+"/announcements.txt";
        std::string url = "https://api.siliconflow.cn/v1/chat/completions"; // 请替换为实际的 API URL

        // 读取文件内容
        std::string content = read_txt_file(file_path);
        if (content.empty()) {
            std::cout << "文件内容为空或无法读取。" << std::endl;
            curl_easy_cleanup(curl);
            curl_global_cleanup();
            return 1;
        }

        // 构建 JSON 负载
        json payload = build_payload(content);

        // 设置 API 密钥
        std::string auth_token = "sk-noqbhjnrrdsbiubaljegnbvohmfxvhbnfnlgeozlppgdfhih"; // 请替换为实际的 API 密钥

        // 发送请求
        std::string response = send_request(url, payload, auth_token);

        // 解析响应
        json response_json = parse_response(response);
        if (response_json.empty()) {
            std::cout << "无法解析响应数据。" << std::endl;
            curl_easy_cleanup(curl);
            curl_global_cleanup();
            return 1;
        }

        // 提取 function 信息
        std::vector<json> functions;
        for (const auto& choice : response_json["choices"]) {
            json message = choice["message"];
            json tool_calls = message["tool_calls"];
            for (const auto& tool_call : tool_calls) {
                if (tool_call["type"] == "function") {
                    functions.push_back(tool_call["function"]);
                }
            }
        }

        if (!functions.empty()) {
            // 保存 function 信息到文件
            std::string output_file = QDir::currentPath().toStdString()+"/functions.txt";
            save_functions(functions, output_file);
            std::cout << "提取的 function 信息已保存到 " << output_file << " 文件中。" << std::endl;
        }
        else {
            std::cout << "没有找到 function 信息。" << std::endl;
        }

        // 清理 libcurl
        curl_easy_cleanup(curl);
    }

    curl_global_cleanup();
    return 0;
}

std::string read_txt_file(const std::string& file_path) {
    std::ifstream fin(file_path);
    if (!fin.is_open()) {
        std::cout << "无法打开输入文件。" << std::endl;
        return "";
    }

    std::stringstream buffer;
    buffer << fin.rdbuf();
    fin.close();
    return buffer.str();
}

json build_payload(const std::string& content) {
    json payload = {
        {"model", "deepseek-ai/DeepSeek-V2.5"},
        {"messages", {
            {
                {"role", "user"},
                {"content", "这是一个有一堆announcement的文本，每个announcement中含有具体事件，请把待办事件名称和事件的开始结束时间和地点写出" + content}
            }
        }},
        {"stream", false},
        {"max_tokens", 4096},
        {"stop", {"null"}},
        {"temperature", 0.7},
        {"top_p", 0.7},
        {"top_k", 50},
        {"frequency_penalty", 0.5},
        {"n", 1},
        {"response_format", {
            {"type", "text"}
        }},
        {"tools", {
            {
                {"type", "function"},
                {"function", {
                    {"description", "<string>"},
                    {"name", "<string>"},
                    {"parameters", {}},
                    {"strict", false}
                }}
            }
        }}
    };
    return payload;
}

std::string send_request(const std::string& url, const json& payload, const std::string& auth_token) {
    CURL* curl;
    CURLcode res;
    std::string response;

    curl = curl_easy_init();
    if (curl) {
        // 设置请求 URL
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());

        // 设置请求头
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, ("Authorization: Bearer " + auth_token).c_str());
        headers = curl_slist_append(headers, "Content-Type: application/json");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

        // 设置请求负载
        std::string payload_str = payload.dump();
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload_str.c_str());

        // 设置回调函数
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteBack);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

        // 发送请求
        res = curl_easy_perform(curl);

        // 检查是否有错误
        if (res != CURLE_OK) {
            std::cerr << "请求失败: " << curl_easy_strerror(res) << std::endl;
        }

        // 清理请求头
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }

    return response;
}

json parse_response(const std::string& response) {
    json response_json;
    try {
        response_json = json::parse(response);
    }
    catch (json::parse_error& e) {
        std::cerr << "JSON 解析错误: " << e.what() << std::endl;
    }
    return response_json;
}

void save_functions(const std::vector<json>& functions, const std::string& file_path) {
    std::ofstream fout(file_path);
    if (!fout.is_open()) {
        std::cout << "无法打开输出文件。" << std::endl;
        return;
    }

    for (const auto& func : functions) {
        fout << func.dump(4) << "\n\n"; // 每个 function 用两个换行分隔
    }

    fout.close();
}
