#include <curl/curl.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <regex>
#include <iomanip>
#include <json.hpp>

using namespace std;
using json = nlohmann::json;

// 配置项
string clientid = "";
string clientsecret = "";
string redirecturi = "http://localhost:5000";
string tokenurl = "https://login.microsoftonline.com/common/oauth2/v2.0/token";
string eventsurl = "https://graph.microsoft.com/v1.0/me/events";

// 文件路径
const string token_file_path = "/path/to/token.txt";

// 全局变量
string authorizationcode;
string accesstoken;

// cURL 回调函数，用于存储响应数据
size_t write_callback(void* contents, size_t size, size_t nmemb, string* output) {
    size_t total_size = size * nmemb;
    if (output) {
        output->append((char*)contents, total_size);
    }
    return total_size;
}

// 执行 cURL 请求
string perform_curl_request(const string& url, const string& post_fields = "", const string& headers = "") {
    CURL* curl = curl_easy_init();
    if (!curl) {
        cerr << "初始化 cURL 失败。" << endl;
        return "";
    }

    string response;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    if (!post_fields.empty()) {
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post_fields.c_str());
    }

    struct curl_slist* header_list = nullptr;
    if (!headers.empty()) {
        header_list = curl_slist_append(header_list, headers.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, header_list);
    }

    CURLcode res = curl_easy_perform(curl);
    if (res != CURLE_OK) {
        cerr << "cURL 请求失败: " << curl_easy_strerror(res) << endl;
    }

    curl_easy_cleanup(curl);
    if (header_list) curl_slist_free_all(header_list);

    return response;
}

// 获取访问令牌
string fetch_access_token(const string& code) {
    string post_fields = "client_id=" + clientid +
                         "&client_secret=" + clientsecret +
                         "&redirect_uri=" + redirecturi +
                         "&code=" + code +
                         "&grant_type=authorization_code";

    string response = perform_curl_request(tokenurl, post_fields);
    if (!response.empty()) {
        json resp_json = json::parse(response);
        if (resp_json.contains("access_token")) {
            accesstoken = resp_json["access_token"];
            cout << "访问令牌获取成功！" << endl;
        } else {
            cerr << "访问令牌获取失败: " << response << endl;
        }
    }
    return accesstoken;
}

// 保存令牌到文件
void store_token(const string& token) {
    ofstream file(token_file_path);
    if (file.is_open()) {
        file << token;
        file.close();
        cout << "访问令牌已保存。" << endl;
    } else {
        cerr << "无法打开文件保存令牌。" << endl;
    }
}

// 读取令牌
string read_token() {
    ifstream file(token_file_path);
    string token;
    if (file.is_open()) {
        getline(file, token);
        file.close();
    }
    return token;
}

// 获取事件列表
vector<map<string, string>> Get_existing_events(const string& token) {
    vector<map<string, string>> events;
    string header = "Authorization: Bearer " + token;
    string response = perform_curl_request(eventsurl, "", header);

    if (!response.empty()) {
        json resp_json = json::parse(response);
        if (resp_json.contains("value")) {
            for (const auto& event : resp_json["value"]) {
                string subject = event["subject"];
                string start = event["start"]["dateTime"];
                string end = event["end"]["dateTime"];
                events.push_back({{"subject", subject}, {"start", start}, {"end", end}});
            }
        }
    } else {
        cerr << "获取事件列表失败。" << endl;
    }
    return events;
}

// 创建新事件
void create_calendar_event(const string& token, const string& subject, const string& start, const string& end) {
    json event_data = {
        {"subject", subject},
        {"start", {{"dateTime", start}, {"timeZone", "UTC"}}},
        {"end", {{"dateTime", end}, {"timeZone", "UTC"}}}
    };

    string header = "Authorization: Bearer " + token;
    string response = perform_curl_request(eventsurl, event_data.dump(), header);

    if (!response.empty()) {
        cout << "事件创建成功: " << subject << endl;
    } else {
        cerr << "事件创建失败。" << endl;
    }
}

// 主函数
int aaa() {
    accesstoken = read_token();

    if (accesstoken.empty()) {
        cout << "访问令牌不存在或已过期，请重新获取。" << endl;
        return 1;
    }

    auto events = Get_existing_events(accesstoken);
    for (const auto& event : events) {
        cout << "已有事件: " << event.at("subject") << endl;
    }

    return 0;
}
