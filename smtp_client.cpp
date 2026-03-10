#include <curl/curl.h>
#include <iostream>
#include <string>


class EmailSender {
public:
    EmailSender(const std::string &username, const std::string &password);
    ~EmailSender();

    void send_email(const std::string &to, const std::string &subject, const std::string &body);

private:
    static size_t payload_source(void *ptr, size_t size, size_t nmemb, void *userp);

    std::string username_;
    std::string password_;
    CURL *curl_;
};

EmailSender::EmailSender(const std::string &username, const std::string &password)
    : username_(username), password_(password), curl_(nullptr) {
    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl_ = curl_easy_init();
}

EmailSender::~EmailSender() {
    if (curl_) {
        curl_easy_cleanup(curl_);
    }
    curl_global_cleanup();
}

size_t EmailSender::payload_source(void *ptr, size_t size, size_t nmemb, void *userp) {
    std::string *data = static_cast<std::string *>(userp);
    size_t buffer_size = size * nmemb;

    if (data->empty()) {
        return 0;
    }

    size_t copy_size = std::min(data->size(), buffer_size);
    memcpy(ptr, data->c_str(), copy_size);
    data->erase(0, copy_size);
    return copy_size;
}

void EmailSender::send_email(const std::string &to, const std::string &subject, const std::string &body) {
    if (curl_) {
        std::string userpwd = username_ + ":" + password_;
        curl_easy_setopt(curl_, CURLOPT_URL, "smtp://smtp.163.com:25");
        curl_easy_setopt(curl_, CURLOPT_USERPWD, userpwd.c_str());
        curl_easy_setopt(curl_, CURLOPT_USE_SSL, CURLUSESSL_ALL);
        curl_easy_setopt(curl_, CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);

        std::string from = "<" + username_ + ">";
        curl_easy_setopt(curl_, CURLOPT_MAIL_FROM, from.c_str());

        struct curl_slist *recipients = nullptr;
        std::string recipient = "<" + to + ">";
        recipients = curl_slist_append(recipients, recipient.c_str());
        curl_easy_setopt(curl_, CURLOPT_MAIL_RCPT, recipients);

        std::string message = "To: " + to + "\r\n";
        message += "Subject: " + subject + "\r\n";
        message += "\r\n";
        message += body;
        message += "\r\n";

        curl_easy_setopt(curl_, CURLOPT_READFUNCTION, payload_source);
        curl_easy_setopt(curl_, CURLOPT_READDATA, &message);
        curl_easy_setopt(curl_, CURLOPT_UPLOAD, 1L);
        curl_easy_setopt(curl_, CURLOPT_VERBOSE, 1L);

        CURLcode res = curl_easy_perform(curl_);

        if (res != CURLE_OK) {
            std::cerr << "发送邮件失败: " << curl_easy_strerror(res) << std::endl;
        } else {
            std::cout << "邮件发送成功！" << std::endl;
        }

        curl_slist_free_all(recipients);
    } else {
        std::cerr << "CURL 初始化失败！" << std::endl;
    }
}

// example
int main() {
    std::string username = "csc3002_demo@163.com";
    std::string password = "YR2gunjBv5fDQt48";

    EmailSender email_sender(username, password);

    std::cout << "请输入收件人邮箱：";
    std::string to;
    std::getline(std::cin, to);

    std::cout << "请输入邮件主题：";
    std::string subject;
    std::getline(std::cin, subject);

    std::cout << "请输入邮件内容：";
    std::string body;
    std::getline(std::cin, body);

    email_sender.send_email(to, subject, body);

    return 0;
}
