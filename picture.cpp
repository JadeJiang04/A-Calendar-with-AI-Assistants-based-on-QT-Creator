#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <curl/curl.h>
#include <json.hpp>

using json = nlohmann::json;

// 回调函数，用于处理libcurl接收到的数据
size_t WriteCallBack(void *ptr, size_t size, size_t nmemb, void *userp){
    ((std::string*)userp)->append((char*)ptr, size * nmemb);
    return size * nmemb;
}
// 获取access_token的函数
std::string get_access_token(){
    const std::string url = "https://aip.baidubce.com/oauth/2.0/token?grant_type=client_credentials"
                            "&client_id=wu4sOwq9ih9o2hQGJExo1VLY"
                            "&client_secret=xtRLtoNUlqHo5pwQBX35Kf34r8BxW0m4";

    CURL* curl;
    CURLcode res;
    std::string response_string;

    curl = curl_easy_init();
    if (curl) {
        // 设置 URL
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        // 设置回调函数以接收响应
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L); // 跳过证书验证
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L); // 跳过证书主机名验证
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallBack);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_string);

        // 执行 HTTP 请求
        res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
            return "";
        }

        // 清理
        curl_easy_cleanup(curl);

        // 解析 JSON 响应，提取 Access Token
        try {
            json response_json = json::parse(response_string);
            if (response_json.contains("access_token")) {
                return response_json["access_token"];
            }
        } catch (const std::exception& e) {
            std::cerr << "Error parsing JSON: " << e.what() << std::endl;
        }
    }
}

std::string base64_encode(const std::string& input) {
    static const char base64_chars[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";

    std::string encoded;
    size_t len = input.size();
    unsigned int octet_a, octet_b, octet_c;

    for (size_t i = 0; i < len;) {
        octet_a = i < len ? static_cast<unsigned char>(input[i++]) : 0;
        octet_b = i < len ? static_cast<unsigned char>(input[i++]) : 0;
        octet_c = i < len ? static_cast<unsigned char>(input[i++]) : 0;

        encoded += base64_chars[octet_a >> 2];
        encoded += base64_chars[((octet_a & 0x03) << 4) + (octet_b >> 4)];
        encoded += base64_chars[((octet_b & 0x0F) << 2) + (octet_c >> 6)];
        encoded += base64_chars[octet_c & 0x3F];

        if (i == len + 1) encoded.pop_back();
        if (i == len + 2) encoded.pop_back();
    }
    size_t mod = len % 3;
    if (mod != 0) {
        encoded.append(3 - mod, '=');
    }

    return encoded;
}

std::string picture_reading(){
    CURL* curl;
    CURLcode res;
    std::string readBuffer;

    std::string access_token = get_access_token();
    if (access_token.empty()) {
        std::cerr<<"token_empty";
    }

    std::string url = "https://aip.baidubce.com/rpc/2.0/ai_custom/v1/wenxinworkshop/image2text/fuyu_8b?access_token=" + access_token;

    // 提示用户输入图片路径
    std::string picture_path;
    picture_path="4.jpg";

    // 读取图片文件并编码为Base64
    std::ifstream file(picture_path, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "文件未找到: " << picture_path << std::endl;
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string image_base64 = base64_encode(buffer.str());
    // 提示用户输入自定义的prompt
    std::string prompt;
    prompt="Please summarize the main idea on the picture and use Chinese to answer the question.";
    // 构建JSON请求体
    json payload = {
        {"prompt", prompt},
        {"image", image_base64}
    };

    std::string response_string;
    std::string payload_str = payload.dump();

    curl = curl_easy_init();
    if (curl) {
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_POST, 1);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload_str.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallBack);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_string);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L); // 跳过证书验证
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L); // 跳过证书主机名验证

        res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
        }
        else {
            // 解析JSON响应
            try {
                json response_json = json::parse(response_string);
                if (response_json.contains("result")) {
                    return response_json["result"];
                } else {
                    std::cout << "No valid result found in response." << std::endl;
                }
            } catch (const std::exception& e) {
                std::cerr << "Error parsing JSON: " << e.what() << std::endl;
            }
        }

        curl_easy_cleanup(curl);
    }
}
