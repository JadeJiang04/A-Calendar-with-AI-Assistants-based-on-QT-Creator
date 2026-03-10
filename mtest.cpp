#include <json.hpp>
#include <iostream>
#include <string>
#include <fstream>
#include <vector>
#include <map>
#include <set>
#include <regex>
#include <iomanip>
#include <sstream>
#include "httplib.h"
#include <curl/curl.h>
// #include <cpr/cpr.h>
#include <QDir>

using namespace std;
using json = nlohmann::json;

// 配置项
const string client_id = "";
const string client_secret = "";
const string tenant_id = "";
const string redirect_uri = "http://localhost:5000";
const string auth_url = "https://login.microsoftonline.com/common/oauth2/v2.0/authorize";
const string token_url = "https://login.microsoftonline.com/common/oauth2/v2.0/token";

// 全局变量存储授权码和访问令牌
string authorization_code;
string access_token;
// 指定文件路径

string dict = QDir::currentPath().toStdString();
string filePath_toget = dict+"/calendar_events.txt";
string file_path_toadd = dict+"/events.txt";
string filePath_token = dict+"/token.txt";

// 将时间格式标准化为 ISO 格式
string normalize_time(const string& time_str) {
    // 清理时间字符串，将空格替换为 'T'，同时保留格式
    string clean_time = regex_replace(time_str, regex(" "), "T");
    // 假设清理后的时间格式为 "2024-12-04T14:00:00"
    stringstream input(clean_time);
    tm tm = {};
    input >> get_time(&tm, "%Y-%m-%dT%H:%M:%S");
    if (input.fail()) {
        cerr << "时间格式解析失败: " << time_str << endl;
        return time_str; // 返回原时间作为备用
    }
    stringstream output;
    output << put_time(&tm, "%Y-%m-%dT%H:%M:%S");
    return output.str();
}

// 启动本地 HTTP 服务器监听授权码
void start_local_server() {
    httplib::Server svr;
    bool code_captured = false;

    svr.Get("/", [&svr, &code_captured](const httplib::Request& req, httplib::Response& res) {
        if (req.has_param("code")) {
            authorization_code = req.get_param_value("code");
            res.set_content("The authorization code has been captured, you can close this window。", "text/plain");
            cout << "捕获的授权码: " << authorization_code << endl;
            code_captured = true;
            svr.stop(); // 捕获授权码后停止服务器
        } else {
            res.set_content("Authorization code not captured, please check OAuth configuration.", "text/plain");
        }
    });
    cout << "启动本地服务器：http://localhost:5000\n等待 OAuth 重定向...\n";
    svr.listen("localhost", 5000);
    if (!code_captured) {
        cerr << "未捕获授权码，程序即将退出。" << endl;
        exit(1);
    }
}

// 自动打开浏览器的函数
void open_browser(const string& url) {
    cout << "准备打开的 URL: " << url << endl;

#ifdef _WIN32
    system(("start \"\" \"" + url + "\"").c_str());
#elif __APPLE__
    system(("open \"" + url + "\"").c_str());
#elif __linux__
    system(("xdg-open \"" + url + "\"").c_str());
#else
    cerr << "不支持的操作系统。\n";
    exit(1);
#endif
}

// 获取访问令牌
// string fetch_access_token() {
//     if (authorization_code.empty()) {
//         cerr << "授权码为空，请确保已完成登录流程。\n";
//         exit(1);
//     }

//     cpr::Response r = cpr::Post(
//         cpr::Url{token_url},
//         cpr::Payload{
//             {"client_id", client_id},
//             {"code", authorization_code},
//             {"redirect_uri", redirect_uri},
//             {"grant_type", "authorization_code"}
//         });

//     if (r.status_code == 200) {
//         json response = json::parse(r.text);
//         access_token = response["access_token"].get<string>();
//         cout << "访问令牌获取成功: " << access_token << endl;
//         return access_token;
//     } else {
//         cerr << "获取访问令牌失败: " << r.status_code << " - " << r.text << endl;
//         return "";
//     }
// }

// 用于接收 libcurl 回调数据
static size_t WCback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

string fetch_access_token(const string& client_id,  const string& redirect_uri, const string& token_url,const string& authorization_code) {
    if (authorization_code.empty()) {
        cerr << "授权码为空，请确保已完成登录流程。" << endl;
        exit(1);
    }

    CURL* curl;
    CURLcode res;
    string readBuffer;
    long http_code = 0;

    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();

    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, token_url.c_str());
        curl_easy_setopt(curl, CURLOPT_POST, 1L);

        // 设置 POST 数据
        string postFields = "client_id=" + client_id +
                            "&code=" + authorization_code +
                            "&redirect_uri=" + redirect_uri +
                            "&grant_type=authorization_code";

        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postFields.c_str());

        // 将响应写入 readBuffer
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WCback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L); // 跳过证书验证
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L); // 跳过证书主机名验证

        // 执行请求
        res = curl_easy_perform(curl);

        // 获取 HTTP 响应码
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);

        // 清理
        curl_easy_cleanup(curl);
    }

    curl_global_cleanup();

    if (res != CURLE_OK) {
        cerr << "CURL 请求失败: " << curl_easy_strerror(res) << endl;
        return "";
    }

    if (http_code == 200) {
        try {
            json response = json::parse(readBuffer);
            string access_token = response["access_token"].get<string>();
            cout << "访问令牌获取成功: " << access_token << endl;
            return access_token;
        } catch (json::exception& e) {
            cerr << "解析 JSON 失败: " << e.what() << endl;
            return "";
        }
    } else {
        cerr << "获取访问令牌失败: HTTP " << http_code << " - " << readBuffer << endl;
        return "";
    }
}


//存储token
void store_token(const string& token,const string& filePath) {
    ofstream token_file(filePath);
    if (token_file.is_open()) {
        token_file << token;
        token_file.close();
        cout << "Token stored successfully." << endl;
    } else {
        cerr << "Failed to open token file." << endl;
    }
}
// 获取已有事件并去重
// 
vector<map<string, string>> get_existing_events(const string& access_token) {
    vector<map<string, string>> events;
    set<string> unique_events;

    string endpoint = "https://graph.microsoft.com/v1.0/me/events";
    CURL* curl;
    CURLcode res;
    string readBuffer;

    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();

    if (curl) {
        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, ("Authorization: Bearer " + access_token).c_str());

        curl_easy_setopt(curl, CURLOPT_URL, endpoint.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WCback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L); // 跳过证书验证
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L); // 跳过证书主机名验证

        res = curl_easy_perform(curl);

        long http_code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);

        // 清理
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);

        if (res != CURLE_OK) {
            cerr << "CURL 请求失败: " << curl_easy_strerror(res) << endl;
        } else if (http_code == 200) {
            try {
                json response = json::parse(readBuffer);
                for (const auto& event : response["value"]) {
                    string start_time = normalize_time(event["start"]["dateTime"].get<string>());
                    string end_time = normalize_time(event["end"]["dateTime"].get<string>());
                    string subject = event["subject"].get<string>();

                    string event_key = subject + "|" + start_time + "|" + end_time;

                    if (unique_events.find(event_key) == unique_events.end()) {
                        events.push_back({
                            {"subject", subject},
                            {"start", start_time},
                            {"end", end_time}
                        });
                        unique_events.insert(event_key);
                    }
                }
            } catch (json::exception& e) {
                cerr << "解析 JSON 失败: " << e.what() << endl;
            }
        } else {
            cerr << "获取日历事件失败: HTTP " << http_code << " - " << readBuffer << endl;
        }
    }

    curl_global_cleanup();

    return events;
}

// 保存事件到文件
void saveEventsToFile(const string& filePath, const vector<map<string, string>>& existing_events) {
    ofstream file(filePath); // 打开指定路径的文件
    if (!file.is_open()) {
        cerr << "无法打开文件: " << filePath << endl;
        return;
    }

    file << "已有的日历事件：" << endl;
    for (const auto& event : existing_events) {
        file << "事件名称: " << event.at("subject") << endl;
        file << "开始时间: " << event.at("start") << endl;
        file << "结束时间: " << event.at("end") << endl;
        file << "------------------------" << endl;
    }

    file.close(); // 关闭文件
    cout << "日历事件已保存到: " << filePath << endl;
}

// 判断事件是否重复
bool is_duplicate_event(const vector<map<string, string>>& existing_events, const string& subject, const string& start, const string& end) {
    string normalized_start = normalize_time(start);
    string normalized_end = normalize_time(end);

    for (const auto& event : existing_events) {
        if (event.at("subject") == subject &&
            event.at("start") == normalized_start &&
            event.at("end") == normalized_end) {
            return true;
        }
    }
    return false;
}

// 从文件读取 Token
string readTokenFromFile(const string& filePath) {
    ifstream token_file(filePath);
    if (!token_file.is_open()) {
        cerr << "无法打开 Token 文件: " << filePath << endl;
        return ""; // 返回空表示文件不可用
    }
    string token;
    getline(token_file, token);
    token_file.close();
    return token;
}

// 创建事件
// void create_calendar_event(const string& access_token, const string& subject, const string& start_time, const string& end_time,
//                         const string& location = "", const string& body = "", const string& timezone = "UTC") {
//     string endpoint = "https://graph.microsoft.com/v1.0/me/events";

//     json event_data = {
//         {"subject", subject},
//         {"start", {{"dateTime", normalize_time(start_time)}, {"timeZone", timezone}}},
//         {"end", {{"dateTime", normalize_time(end_time)}, {"timeZone", timezone}}}
//     };
//     if (!location.empty()) event_data["location"] = {{"displayName", location}};
//     if (!body.empty()) event_data["body"] = {{"content", body}, {"contentType", "text"}};

//     cpr::Response r = cpr::Post(cpr::Url{endpoint},
//                                 cpr::Header{{"Authorization", "Bearer " + access_token}, {"Content-Type", "application/json"}},
//                                 cpr::Body{event_data.dump()});
//     if (r.status_code == 201) {
//         cout << "事件 '" << subject << "' 创建成功！" << endl;
//     } else {
//         cerr << "事件创建失败: " << r.status_code << " - " << r.text << endl;
//     }
// }


// 创建日历事件
void create_calendar_event(const string& access_token, const string& subject, const string& start_time, const string& end_time,
                        const string& location = "", const string& body = "", const string& timezone = "UTC") {
    string endpoint = "https://graph.microsoft.com/v1.0/me/events";

    json event_data = {
        {"subject", subject},
        {"start", {{"dateTime", normalize_time(start_time)}, {"timeZone", timezone}}},
        {"end", {{"dateTime", normalize_time(end_time)}, {"timeZone", timezone}}}
    };
    if (!location.empty()) event_data["location"] = {{"displayName", location}};
    if (!body.empty()) event_data["body"] = {{"content", body}, {"contentType", "text"}};

    CURL* curl;
    CURLcode res;
    string readBuffer;

    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();

    if (curl) {
        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, ("Authorization: Bearer " + access_token).c_str());
        headers = curl_slist_append(headers, "Content-Type: application/json");

        curl_easy_setopt(curl, CURLOPT_URL, endpoint.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, event_data.dump().c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WCback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L); // 跳过证书验证
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L); // 跳过证书主机名验证

        res = curl_easy_perform(curl);

        long http_code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);

        // 清理
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);

        if (res != CURLE_OK) {
            cerr << "CURL 请求失败: " << curl_easy_strerror(res) << endl;
        } else if (http_code == 201) {
            cout << "事件 '" << subject << "' 创建成功！" << endl;
        } else {
            cerr << "事件创建失败: " << http_code << " - " << readBuffer << endl;
        }
    }

    curl_global_cleanup();
}

// 解析事件文件
vector<map<string, string>> parse_events_from_file(const string& file_path) {
    vector<map<string, string>> events;
    ifstream file(file_path);
    if (!file.is_open()) {
        cerr << "无法打开文件: " << file_path << endl;
        exit(1);
    }

    map<string, string> event;
    string line;
    while (getline(file, line)) {
        if (line.empty()) {
            if (!event.empty()) {
                events.push_back(event);
                event.clear();
            }
            continue;
        }

        size_t delimiter_pos = line.find(": ");
        if (delimiter_pos != string::npos) {
            string key = line.substr(0, delimiter_pos);
            string value = line.substr(delimiter_pos + 2);
            event[key] = value;
        }
    }
    if (!event.empty()) {
        events.push_back(event);
    }
    return events;
}

// 主程序
int outlook() {
    try {
        string token;
        // 检查是否有存储的 Token
        token = readTokenFromFile(filePath_token);

        // 如果没有存储的 Token 或获取事件失败，则重新登录获取 Token
        if (token.empty() || get_existing_events(token).empty()) {
            cout << "Token 不存在或无效，正在重新获取...\n";

            string login_url = auth_url +
                "?client_id=" + client_id +
                "&response_type=code" +
                "&redirect_uri=" + redirect_uri +
                "&scope=offline_access%20https://graph.microsoft.com/.default" +
                "&state=12345";
            cout << "正在自动打开浏览器以进行认证...\n";
            open_browser(login_url);
            start_local_server();
            token = fetch_access_token(client_id,redirect_uri,token_url,authorization_code);
            store_token(token, filePath_token); // 存储新获取的 Token
        }

        // 使用有效的 Token 获取已有事件
        auto existing_events = get_existing_events(token);

        // 保存事件到文件
        saveEventsToFile(filePath_toget, existing_events);

        // 解析要添加的事件文件
        auto events = parse_events_from_file(file_path_toadd);
        for (const auto& event : events) {
            string start_time = event.at("开始时间");
            string end_time = event.at("结束时间");
            string subject = event.at("事件名称");
            string location = event.at("事件地点");
            string body = event.at("事件备注");

            if (is_duplicate_event(existing_events, subject, start_time, end_time)) {
                cout << "Event '" << subject << "' already exists, skipping." << endl;
                continue;
            }

            create_calendar_event(token, subject, start_time, end_time, location, body);
        }
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
        return 1;
    }

    return 0;
}
