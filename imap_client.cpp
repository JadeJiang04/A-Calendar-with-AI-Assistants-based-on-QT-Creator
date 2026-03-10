#include <curl/curl.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <sys/stat.h>
#include <QDir>

// 回调函数，将响应的数据写入内存中
static size_t WriteCallback(void *contents, size_t size, size_t nmemb, void *userp)
{
    size_t realsize = size * nmemb;
    std::string *mem = static_cast<std::string *>(userp);
    mem->append(static_cast<char *>(contents), realsize);
    return realsize;
}

// 检查并创建目录
bool ensureDirectoryExists(const std::string &dir)
{
#ifdef _WIN32
    struct _stat info;
    if (_stat(dir.c_str(), &info) != 0)
    {
        // 目录不存在，创建
        QString qstr=(dir.c_str());
        QDir dir(qstr);
        return dir.mkdir(qstr) == 0;
    }
    else if (info.st_mode & _S_IFDIR)
    {
        // 目录存在
        return true;
    }
    else
    {
        // 存在但不是目录
        return false;
    }
#else
    struct stat info;
    if (stat(dir.c_str(), &info) != 0)
    {
        // 目录不存在，创建
        return mkdir(dir.c_str(), 0755) == 0;
    }
    else if (info.st_mode & S_IFDIR)
    {
        // 目录存在
        return true;
    }
    else
    {
        // 存在但不是目录
        return false;
    }
#endif
}

class MailClient
{
public:
    MailClient(const std::string &username,
               const std::string &password,
               const std::string &server = "imap.163.com",
               const std::string &protocol = "imaps",
               const std::string &mailbox = "INBOX")
        : username(username), password(password), server(server), protocol(protocol), mailbox(mailbox)
    {
        outputDir = "./mails";
        initCurl();
    }

    ~MailClient()
    {
        cleanupCurl();
    }

    void setOutputDir(const std::string &dir)
    {
        outputDir = dir;
    }

    void setMailCount(int count)
    {
        if (count < 0)
        {
            std::cerr << "Mail count cannot be negative.\n";
            mailCount = 0;
        }
        else
        {
            mailCount = count;
        }
    }

    bool fileExists(const std::string &filename)
    {
        struct stat buffer;
        return (stat(filename.c_str(), &buffer) == 0);
    }

    void setMailbox(const std::string &mailbox)
    {
        this->mailbox = mailbox;
    }

    void setSearchCriteria(const std::string &criteria)
    {
        searchCriteria = criteria;
    }

    bool fetchMails()
    {
        if (!ensureDirectoryExists(outputDir))
        {
            std::cerr << "Failed to create or access directory: " << outputDir << "\n";
            return false;
        }

        // 获取所有邮件的序号
        std::vector<int> allIndices = getAllMessageIndices();
        if (allIndices.empty())
        {
            std::cerr << "No messages found or failed to retrieve message indices.\n";
            return false;
        }

        // 从最新邮件开始取指定数量的邮件
        std::sort(allIndices.begin(), allIndices.end());
        int totalCount = static_cast<int>(allIndices.size());
        int start = 0;
        int end = totalCount;

        if (mailCount > 0 && mailCount < totalCount)
        {
            start = totalCount - mailCount;
        }

        std::cout << "Total messages found: " << totalCount << ". Fetching from index " << start + 1 << " to " << end << ".\n";

        // 逐封获取并保存
        for (int i = start; i < end; i++)
        {
            int msgIndex = allIndices[i];

            // 构造文件名
            std::string filename = outputDir + "/" + std::to_string(msgIndex) + ".eml";

            // 检查文件是否存在
            if (fileExists(filename))
            {
                continue; // 跳过本次循环，继续下一个邮件
            }

            std::cout << "Fetching message index: " << msgIndex << std::endl;
            if (!fetchAndSaveMessage(msgIndex))
            {
                std::cerr << "Failed to fetch message " << msgIndex << "\n";
            }
            else
            {
                std::cout << "Message " << msgIndex << " saved.\n";
            }
        }

        return true;
    }

    int mails_number(){
        std::vector<int> allIndices = getAllMessageIndices();
        return static_cast<int>(allIndices.size());
    }


private:
    std::string username;
    std::string password;
    std::string server;
    std::string protocol;
    std::string mailbox;
    std::string outputDir;
    int mailCount = 15;
    std::string searchCriteria = "ALL";

    CURL *curl = nullptr;

    void initCurl()
    {
        // 初始化 libcurl
        curl_global_init(CURL_GLOBAL_DEFAULT);
        curl = curl_easy_init();
        if (!curl)
        {
            std::cerr << "Failed to initialize curl\n";
            curl_global_cleanup();
            throw std::runtime_error("Failed to initialize curl");
        }

        // 设置用户名和密码
        curl_easy_setopt(curl, CURLOPT_USERNAME, username.c_str());
        curl_easy_setopt(curl, CURLOPT_PASSWORD, password.c_str());

        // 使用 SSL
        curl_easy_setopt(curl, CURLOPT_USE_SSL, (long)CURLUSESSL_ALL);
        // 设置验证选项（根据需要调整）
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);

        // 设置默认的回调函数，以便在不发送 SEARCH 或 FETCH 时不会收到数据
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        std::string defaultData;
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &defaultData);
    }

    void cleanupCurl()
    {
        if (curl)
        {
            curl_easy_cleanup(curl);
            curl_global_cleanup();
        }
    }

    std::string getMailboxUrl() const
    {
        return protocol + "://" + server + "/" + mailbox;
    }

    // 使用 SEARCH 获取所有符合条件的邮件序号列表
    std::vector<int> getAllMessageIndices()
    {
        std::vector<int> msgIndices;
        std::string responseData;

        // 设置 URL 到指定的邮箱
        curl_easy_setopt(curl, CURLOPT_URL, getMailboxUrl().c_str());
        // 设置为 SEARCH 命令
        std::string searchCommand = "SEARCH " + searchCriteria;
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, searchCommand.c_str());
        // 设置回调函数和数据
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseData);

        // 执行命令
        CURLcode res = curl_easy_perform(curl);

        if (res != CURLE_OK)
        {
            std::cerr << "Error performing SEARCH: " << curl_easy_strerror(res) << "\n";
            return msgIndices;
        }

        // 输出响应数据进行调试
        std::cout << "SEARCH Response:\n"
                  << responseData << "\n";

        // 检查响应数据是否包含 SEARCH 结果
        size_t pos = responseData.find("SEARCH");
        if (pos == std::string::npos)
        {
            std::cerr << "SEARCH response does not contain valid indices: " << responseData << "\n";
            return msgIndices;
        }

        // 解析 SEARCH 结果
        std::string searchLine = responseData.substr(pos);
        std::istringstream iss(searchLine);
        std::string token;
        iss >> token; // 跳过 "SEARCH"
        while (iss >> token)
        {
            try
            {
                int idx = std::stoi(token);
                msgIndices.push_back(idx);
            }
            catch (const std::exception &e)
            {
                std::cerr << "Error parsing index: " << token << " (" << e.what() << ")\n";
            }
        }

        return msgIndices;
    }

    // 根据给定的邮件序号获取邮件内容，并保存到文件中
    bool fetchAndSaveMessage(int msgIndex)
    {
        std::string responseData;

        // 使用 MAILINDEX 参数来获取特定序号的邮件内容
        std::string url = getMailboxUrl() + "/;MAILINDEX=" + std::to_string(msgIndex);

        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        // 不使用 CUSTOMREQUEST，而是让 libcurl 自动执行 FETCH
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, NULL);

        // 设置回调函数和数据
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseData);

        CURLcode res = curl_easy_perform(curl);
        if (res != CURLE_OK)
        {
            std::cerr << "Error fetching message " << msgIndex << ": " << curl_easy_strerror(res) << "\n";
            return false;
        }

        if (responseData.empty())
        {
            std::cerr << "Fetched message " << msgIndex << " is empty.\n";
            return false;
        }

        // 将 responseData 全部写入文件
        std::string filename = outputDir + "/" + std::to_string(msgIndex) + ".eml";
        std::ofstream ofs(filename, std::ios::binary);
        if (!ofs)
        {
            std::cerr << "Failed to open file for writing: " << filename << "\n";
            return false;
        }

        ofs.write(responseData.data(), responseData.size());
        ofs.close();
        return true;
    }
};


int Collect_mails(int num,std::string username,std::string password)
{
    MailClient client(username, password);
    QString runPth = QDir::currentPath()+"/scheduleFile";
    QDir dir(runPth);
    if(!dir.exists())dir.mkdir(runPth);
    client.setOutputDir(QDir::currentPath().toStdString()+"/mails");  // 设置保存邮件的目录
    client.setMailCount(num);        // 设置要获取的邮件数量 0表示全部
    client.setMailbox("INBOX");      // 设置要访问的邮箱目录
    client.setSearchCriteria("ALL"); // 设置搜索条件 未读邮件: UNSEEN 已读邮件: SEEN 所有邮件: ALL
    if (client.fetchMails())return client.mails_number();
    else return -1;
}
