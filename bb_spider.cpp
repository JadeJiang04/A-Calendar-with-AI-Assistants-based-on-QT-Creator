#include <iostream>
#include <string>
#include <curl/curl.h>
#include <QString>
#include <QRegularExpression>
#include <QVector>
#include <QDebug>
#include <QFile>
#include <QTextStream>

using namespace std;

// 忽略回调函数
size_t ignore_callback(void *ptr, size_t size, size_t nmemb, void *userdata) {
    return size * nmemb; // 忽略响应体
}

// 数据写入回调函数
size_t WCB(void* contents, size_t size, size_t nmemb, string* userp) {
    size_t totalSize = size * nmemb;
    userp->append(static_cast<char*>(contents), totalSize);
    return totalSize;
}

// URL 编码
string url_encode(const string &value) {
    CURL *curl = curl_easy_init();
    if (curl) {
        char *output = curl_easy_escape(curl, value.c_str(), value.length());
        if (output) {
            string encoded_str(output);
            curl_free(output);
            curl_easy_cleanup(curl);
            return encoded_str;
        }
        curl_easy_cleanup(curl);
    }
    return "";
}

// 登录函数
bool login(const string& username, const string& password, const string& cookiefile) {
    CURL* curl_ = curl_easy_init();
    if (!curl_) {
        cerr << "Failed to initialize cURL handle." << endl;
        return false;
    }

    curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, ignore_callback);
    curl_easy_setopt(curl_, CURLOPT_COOKIEJAR, cookiefile.c_str());
    curl_easy_setopt(curl_, CURLOPT_COOKIEFILE, cookiefile.c_str());

    string encoded_username = url_encode(username);
    string encoded_password = url_encode(password);
    string loginInfo = "UserName=cuhksz%5C" + encoded_username + 
                       "&Kmsi=true&AuthMethod=FormsAuthentication&Password=" + encoded_password;

    curl_easy_setopt(curl_, CURLOPT_POSTFIELDS, loginInfo.c_str());
    curl_easy_setopt(curl_, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl_, CURLOPT_URL, 
        "https://sts.cuhk.edu.cn/adfs/oauth2/authorize?response_type=code&client_id=4b71b947-7b0d-4611-b47e-0ec37aabfd5e"
        "&redirect_uri=https://bb.cuhk.edu.cn/webapps/bb-SSOIntegrationOAuth2-BBLEARN/authValidate/getCode"
        "&client-request-id=dd5ffbba-e761-453e-e58f-014001000089");

    curl_easy_setopt(curl_, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl_, CURLOPT_SSL_VERIFYHOST, 0L);

    CURLcode res = curl_easy_perform(curl_);
    long redirect_count = 0;
    curl_easy_getinfo(curl_, CURLINFO_REDIRECT_COUNT, &redirect_count);

    if (res != CURLE_OK) {
        cerr << "Login failed because: " << curl_easy_strerror(res) << endl;
    } else if (redirect_count > 0) {
        cout << "Login successfully!" << endl;
    } else {
        cerr << "Username or Password incorrect!" << endl;
    }

    curl_easy_cleanup(curl_);
    return (res == CURLE_OK && redirect_count > 0);
}

// GET 请求函数
/**
 * Performs an HTTP GET request to the specified URL and returns the response.
 *
 * @param url The URL to send the GET request to.
 * @param cookiefile The path to the cookie file to use for the request.
 * @return The response data from the GET request.
 */
string HttpGet(const string& url, const string& cookiefile);
string HttpGet(const string& url, const string& cookiefile) {
    CURL* curl = curl_easy_init();
    string response;

    if (curl) {
        cout << "Initialized cURL handle." << endl;
        
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        cout << "Set URL to " << url << endl;

        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WCB);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        cout << "Set write function and data." << endl;

        curl_easy_setopt(curl, CURLOPT_COOKIEFILE, cookiefile.c_str());
        cout << "Using cookies from file: " << cookiefile << endl;

        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        cout << "Set to follow redirects." << endl;

        // 暂时禁用 SSL 验证
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
        cout << "Disabled SSL verification for testing." << endl;

        // 调试模式
        curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);
        cout << "Enabled verbose output for debugging." << endl;

        CURLcode res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            cerr << "Curl GET request failed: " << curl_easy_strerror(res) << endl;
        } else {
            cout << "Curl GET request succeeded." << endl;
            cout << "Response data size: " << response.size() << " bytes." << endl;
        }

        // // 将响应保存到文件以便手动检查
        // ofstream outFile("response.html");
        // if (outFile.is_open()) {
        //     outFile << response;
        //     outFile.close();
        //     cout << "Response saved to response.html for inspection." << endl;
        // } else {
        //     cerr << "Failed to open file to save response." << endl;
        // }

        curl_easy_cleanup(curl);
        cout << "Cleaned up cURL handle." << endl;
    } else {
        cerr << "Failed to initialize cURL handle." << endl;
    }

    return response;
}
// 提取公告
// 提取公告的函数
#include <QString>
#include <QRegularExpression>
#include <QVector>
#include <QDebug>

QString removeHtmlTagsAndExtractLinks(const QString &htmlContent) {
    QRegularExpression htmlTagRegex("<[^>]*>");
    QRegularExpression linkRegex(R"(https?://\S+)");
    QRegularExpression nbspRegex("&nbsp;");

    // 移除 HTML 标签
    QString textWithoutTags = htmlContent;
    textWithoutTags.remove(htmlTagRegex);
    textWithoutTags.replace(nbspRegex," ");
    // 查找并保留链接
    QRegularExpressionMatchIterator linksIterator = linkRegex.globalMatch(textWithoutTags);
    while (linksIterator.hasNext()) {
        QRegularExpressionMatch match = linksIterator.next();
        // 将找到的链接用方括号标记，以便区分
        textWithoutTags.replace(match.captured(0), "[" + match.captured(0) + "]");
    }

    return textWithoutTags;
}

QVector<QString> ExtractAnnouncements(const QString &html) {
    QString htmlCopy = html;
    htmlCopy.replace(QRegularExpression("\n"), " ");

    QVector<QString> announcements;
    // 使用正则表达式匹配公告的标题、时间、内容和发布者信息
    QRegularExpression announcementRegex(R"(<h3 class="item".*?>(.*?)</h3>.*?<span>Posted on: (.*?)</span>.*?<div class="vtbegenerated">(.*?)</div>.*?<span>Posted by:</span>\s*(.*?)</p>)",
                                         QRegularExpression::CaseInsensitiveOption);

    QRegularExpressionMatchIterator matchIterator = announcementRegex.globalMatch(htmlCopy);
    int count = 0;

    while (matchIterator.hasNext()) {
        QRegularExpressionMatch match = matchIterator.next();
        count++;
        qDebug() << "Match" << count << ":";

        QString title = match.captured(1);
        QString postedOn = match.captured(2);
        QString content = match.captured(3);
        QString postedBy = match.captured(4);

        // 格式化并存储公告信息
        if (postedOn.contains("2025")&&(postedOn.contains("April")||postedOn.contains("May"))){
            QString announcement = QString("Title: %1\nPosted on: %2\nContent: %3\nPosted by: %4\n")
                .arg(title, postedOn, content, postedBy);
            announcements.push_back(removeHtmlTagsAndExtractLinks(announcement));
        }

        qDebug() << "Found announcement:" << title;
    }

    return announcements;
}

// 保存到文本文件
void SaveToTxt(const QVector<QString>& data, const QString& filename) {
    QFile file(filename);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        for (const auto& item : data) {
            out << item << "\n";
        }
        qDebug() << "Data saved to" << filename;
    } else {
        qCritical() << "Failed to open file:" << filename;
    }
}

int log(string username, string password){
    CURLcode global_init = curl_global_init(CURL_GLOBAL_DEFAULT);
    if (global_init != CURLE_OK) {
        cerr << "curl_global_init() failed: " << curl_easy_strerror(global_init) << endl;
        return 1;
    }

    string u = "123030055";
    string p = "Qy!!03302916";
    const string cookiefile = "bbCookies_" + username + ".txt";

    if (!login(username, password, cookiefile)) {
        curl_global_cleanup();
        return -1;
    }
    return 1;
}

int spider(string username, string password) {
    // 初始化 cURL 全局状态
    CURLcode global_init = curl_global_init(CURL_GLOBAL_DEFAULT);
    if (global_init != CURLE_OK) {
        cerr << "curl_global_init() failed: " << curl_easy_strerror(global_init) << endl;
        return 1;
    }

    string u = "123030055";
    string p = "Qy!!03302916";
    const string cookiefile = "bbCookies_" + username + ".txt";

    cout << "Welcome to the CUHK BB Spider!" << endl;

    // 登录
    if (!login(username, password, cookiefile)) {
        curl_global_cleanup();
        return -1;
    }

    // 更新后的公告页面URL
    const string announcements_url = "https://bb.cuhk.edu.cn/webapps/blackboard/execute/announcement?method=search&context=mybb&handle=my_announcements&returnUrl=/webapps/portal/execute/tabs/tabAction?tab_tab_group_id=_1_1&tabId=_1_1&forwardUrl=index.jsp"; // 假设这是正确的URL
    string announcementsHtml = HttpGet(announcements_url, cookiefile);
    // // savee to html
    // ofstream outFile("announcementstest.html");
    // if (outFile.is_open()) {
    //     outFile << announcementsHtml;
    //     outFile.close();
    //     cout << "Response saved to announcementstes.html for inspection." << endl;
    // } else {
    //     cerr << "Failed to open file to save response." << endl;
    // }

    // 提取并保存公告
    QVector<QString> announcements = ExtractAnnouncements(QString::fromStdString(announcementsHtml));
    cout << "announcements size:" << announcements.size() <<endl;
    cout<< "Here is after announcement"<<endl;
    if (announcements.empty()) {
        cerr << "No announcements found. Check the page structure or cookies.\n";
    } else {
        SaveToTxt(announcements, "announcements.txt");
        cout << "Fetched " << announcements.size() << " announcements.\n";
    }

    // 清理 cURL 全局状态
    curl_global_cleanup();
    return 0;
}


