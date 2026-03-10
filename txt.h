#ifndef TXT_H
#define TXT_H
#include <iostream>
#include <string>
#include <curl/curl.h>
#include <json.hpp>
#include <Qstring>
#include <Qfile>
#include <QJsonDocument>
#include <QFileDialog>

using json = nlohmann::json;

// 回调函数处理响应数据
static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

std::string AI(std::string user_input) {
    CURL* curl;
    CURLcode res;
    std::string response;

    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();

    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, "https://ark.cn-beijing.volces.com/api/v3/chat/completions");

        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        headers = curl_slist_append(headers, "Authorization: Bearer c58eb46c-548f-400c-ad55-e89036cc2d76");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

        // const char* json_data = R"({
        //     "model": "doubao-1-5-thinking-pro-250415",
        //     "messages": [
        //         {"role": "user", "content": "你好"}
        //     ]
        // })";

        std::string prompt = "请根据我提供的prompt提供建议：";

        QString filePath=(QString(QDir::currentPath()+"\\announcements.txt"));
        QFile file1(filePath);
        QTextStream in(&file1);
        if (!file1.open(QIODevice::ReadOnly | QIODevice::Text))
            qDebug() << "无法打开文件：" << file1.errorString();
        QString content=in.readAll();
        prompt = content.toStdString();
        file1.close();
        // std::cerr<<prompt<<std::endl;

        json payload = {
            {"model", "doubao-1-5-thinking-pro-250415"},
            {"messages", {{{"role", "user"}, {"content", user_input+"\n"+prompt}}}}
        };

        std::string payload_str = payload.dump();
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload_str.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, strlen(payload_str.c_str()));
        // curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_data);
        // curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, strlen(json_data));

        // SSL配置
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);



        // 回调设置
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

        res = curl_easy_perform(curl);

        // 清理资源
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);

        // 处理响应
        try {
            if (res != CURLE_OK) {
                json error = {
                    {"error", curl_easy_strerror(res)},
                    {"error_code", 500}
                };
                std::cerr<<1<<std::endl;
                std::cerr << error.dump(4) << std::endl;
                return "";
            }

            // 解析并格式化JSON响应
            json json_response = json::parse(response);
            std::cerr<<2<<std::endl;
            return json_response["choices"][0]["message"]["content"];

        } catch (const json::parse_error& e) {
            json error = {
                {"error", "Invalid JSON response"},
                {"response", response},
                {"exception", e.what()}
            };
            std::cerr << error.dump(4) << std::endl;
            std::cerr<<3<<std::endl;
            return "";
        }
    }
    curl_global_cleanup();
    std::cerr<<0<<std::endl;
    return "";
}

#endif // TXT_H
