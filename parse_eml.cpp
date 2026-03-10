#include <iconv.h>
#include <iostream>
#include <fstream>
#include <regex>
#include <string>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <cerrno>
#include <ctime>
#include <iomanip>
#include <QDir>

class EMLParser
{
public:
    EMLParser(const std::string &filename);
    bool parse();
    std::string getTo() const;
    std::string getFrom() const;
    std::string getDate() const;
    std::string getTextContent() const;
    time_t getUnixTime() const;

private:
    std::string m_filename;
    std::string m_emailContent;
    std::string m_headers;
    std::string m_body;
    time_t m_unixTime;

    std::string m_to;
    std::string m_from;
    std::string m_date;
    std::string m_textContent;

    // 辅助函数
    std::string DecodeBase64(const std::string &encoded);
    std::string DecodeQuotedPrintable(const std::string &encoded);
    std::string DecodeMIME(const std::string &encoded);
    std::string StripHTML(const std::string &html);
    std::string UnfoldHeaders(const std::string &headers);
    std::string ConvertEncoding(const std::string &input, const std::string &fromCharset, const std::string &toCharset = "utf-8");
    std::string ExtractCharset(const std::string &contentType);
    void parseHeaders();
    void parseBody();
    std::vector<std::string> splitParts(const std::string &body, const std::string &boundary);
};

// 构造函数
EMLParser::EMLParser(const std::string &filename) : m_filename(filename)
{
}

// 获取Unix时间戳
time_t EMLParser::getUnixTime() const
{
    return m_unixTime;
}

// 解析邮件
bool EMLParser::parse()
{
    std::ifstream emlFile(m_filename, std::ios::in | std::ios::binary);
    if (!emlFile)
    {
        std::cerr << "无法打开文件：" << m_filename << std::endl;
        return false;
    }

    // 读取整个文件内容
    std::stringstream buffer;
    buffer << emlFile.rdbuf();
    m_emailContent = buffer.str();
    emlFile.close();

    // 分离头和体
    size_t headerEnd = m_emailContent.find("\r\n\r\n");
    if (headerEnd == std::string::npos)
        headerEnd = m_emailContent.find("\n\n");
    if (headerEnd == std::string::npos)
    {
        std::cerr << "无法找到邮件头和邮件体的分隔符。" << std::endl;
        return false;
    }

    m_headers = m_emailContent.substr(0, headerEnd);
    m_body = m_emailContent.substr(headerEnd + ((m_emailContent[headerEnd + 1] == '\n') ? 2 : 4));

    // 对头部进行 unfold
    m_headers = UnfoldHeaders(m_headers);

    parseHeaders();
    parseBody();

    return true;
}

// 获取收件人
std::string EMLParser::getTo() const
{
    return m_to;
}

// 获取发件人
std::string EMLParser::getFrom() const
{
    return m_from;
}

// 获取日期
std::string EMLParser::getDate() const
{
    return m_date;
}

// 获取文本内容
std::string EMLParser::getTextContent() const
{
    return m_textContent;
}

// 转义JSON字符串中的特殊字符
std::string escapeJsonString(const std::string& input)
{
    std::string output;
    for (char c : input)
    {
        switch (c)
        {
        case '\"':
            output += "\\\"";
            break;
        case '\\':
            output += "\\\\";
            break;
        case '\b':
            output += "\\b";
            break;
        case '\f':
            output += "\\f";
            break;
        case '\n':
            output += "\\n";
            break;
        case '\r':
            output += "\\r";
            break;
        case '\t':
            output += "\\t";
            break;
        default:
            if ('\x00' <= c && c <= '\x1f')
            {
                // 控制字符，使用转义序列
                std::ostringstream oss;
                oss << "\\u00" 
                    << std::setw(2) 
                    << std::setfill('0') 
                    << std::hex 
                    << std::uppercase 
                    << (static_cast<unsigned int>(c));
                output += oss.str();
            }
            else
            {
                output += c;
            }
        }
    }
    return output;
}

// 解码Base64
std::string EMLParser::DecodeBase64(const std::string &encoded)
{
    static const std::string base64_chars =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";
    std::string decoded;
    std::vector<int> T(256, -1);
    for (int i = 0; i < 64; i++)
    {
        T[base64_chars[i]] = i;
    }
    int val = 0, valb = -8;
    for (unsigned char c : encoded)
    {
        if (T[c] == -1)
            continue;
        val = (val << 6) + T[c];
        valb += 6;
        if (valb >= 0)
        {
            decoded.push_back(char((val >> valb) & 0xFF));
            valb -= 8;
        }
    }
    return decoded;
}

// 解码Quoted-Printable
std::string EMLParser::DecodeQuotedPrintable(const std::string &encoded)
{
    std::string decoded;
    for (size_t i = 0; i < encoded.length(); ++i)
    {
        if (encoded[i] == '_')
        {
            decoded += ' ';
        }
        else if (encoded[i] == '=')
        {
            if (i + 2 < encoded.length())
            {
                std::string hex = encoded.substr(i + 1, 2);
                char ch = static_cast<char>(strtol(hex.c_str(), nullptr, 16));
                decoded += ch;
                i += 2;
            }
        }
        else
        {
            decoded += encoded[i];
        }
    }
    return decoded;
}

// 解码MIME编码的字符串
std::string EMLParser::DecodeMIME(const std::string &encoded)
{
    std::regex mimeEncodedRegex(R"(=\?([^\?]+)\?([BQbq])\?([^?]+)\?=)");
    std::smatch mimeMatch;
    std::string decoded = encoded;
    while (std::regex_search(decoded, mimeMatch, mimeEncodedRegex))
    {
        std::string charset = mimeMatch[1].str(); // 通常为UTF-8或其他
        std::string encoding = mimeMatch[2].str();
        std::string encodedText = mimeMatch[3].str();
        std::string decodedText;
        if (encoding == "B" || encoding == "b")
        {
            decodedText = DecodeBase64(encodedText);
        }
        else if (encoding == "Q" || encoding == "q")
        {
            decodedText = DecodeQuotedPrintable(encodedText);
        }
        decoded.replace(mimeMatch.position(0), mimeMatch.length(0), decodedText);
    }
    return decoded;
}

// 从HTML中移除标签，简单的HTML转文本（不完善，但用于示例）
std::string EMLParser::StripHTML(const std::string &html)
{
    std::string text = html;
    // 移除所有<script>...</script>内容
    {
        std::regex scriptRegex("<script.*?>[\\s\\S]*?<\\/script>", std::regex::icase);
        text = std::regex_replace(text, scriptRegex, "");
    }
    // 移除所有<style>...</style>内容
    {
        std::regex styleRegex("<style.*?>[\\s\\S]*?<\\/style>", std::regex::icase);
        text = std::regex_replace(text, styleRegex, "");
    }
    // 移除所有HTML标签
    {
        std::regex tagRegex("<[^>]+>");
        text = std::regex_replace(text, tagRegex, "");
    }
    // 去掉首尾空白
    while (!text.empty() && (text.back() == ' ' || text.back() == '\r' || text.back() == '\n' || text.back() == '\t'))
        text.pop_back();
    while (!text.empty() && (text.front() == ' ' || text.front() == '\r' || text.front() == '\n' || text.front() == '\t'))
        text.erase(text.begin());
    return text;
}

// 将头部中折行的行合并到上一行
std::string EMLParser::UnfoldHeaders(const std::string &headers)
{
    std::stringstream ss(headers);
    std::string line;
    std::string unfolded;
    bool firstLine = true;
    while (std::getline(ss, line))
    {
        // 移除行尾的\r
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        if (!firstLine && !line.empty() && (line[0] == ' ' || line[0] == '\t'))
        {
            // 去掉行首空白后直接拼接到上一行末尾
            size_t startPos = line.find_first_not_of(" \t");
            if (startPos == std::string::npos)
            {
                // 这行全是空白，直接略过
                continue;
            }
            unfolded += line.substr(startPos);
        }
        else
        {
            if (!firstLine)
            {
                unfolded += "\r\n";
            }
            unfolded += line;
            firstLine = false;
        }
    }
    return unfolded;
}

// 使用iconv进行字符集转换的函数
std::string EMLParser::ConvertEncoding(const std::string &input, const std::string &fromCharset, const std::string &toCharset)
{
    if (fromCharset.empty() || toCharset.empty())
    {
        std::cerr << "字符集转换失败：源字符集或目标字符集为空。" << std::endl;
        return input; // 返回原始数据
    }

    // 将字符集名称转换为小写以确保一致性
    std::string from = fromCharset;
    std::string to = toCharset;
    std::transform(from.begin(), from.end(), from.begin(), ::tolower);
    std::transform(to.begin(), to.end(), to.begin(), ::tolower);

    if (from == to)
    {
        // 如果字符集一致，无需转换
        return input;
    }

    iconv_t cd = iconv_open(to.c_str(), from.c_str());
    if (cd == (iconv_t)-1)
    {
        std::cerr << "iconv_open失败：无法从 " << fromCharset << " 转换到 " << toCharset << std::endl;
        std::cerr << "可能的原因：字符集名称不正确或系统不支持该字符集。" << std::endl;
        return input; // 返回原始数据
    }

    // iconv需要char*指针，不能保证std::string内部连续性不变，因此使用临时缓冲
    const char *inbuf = input.c_str();
    size_t inbytesleft = input.size();
    size_t outbytesleft = input.size() * 4 + 64; // 给足够的缓冲以防转换后变大
    std::vector<char> outbuf(outbytesleft, 0);

    char *outptr = outbuf.data();
    size_t ret = iconv(cd, const_cast<char **>(&inbuf), &inbytesleft, &outptr, &outbytesleft);
    if (ret == (size_t)-1)
    {
        // 转换失败时输出详细错误信息
        std::cerr << "iconv转换失败，errno=" << errno << std::endl;
        switch (errno)
        {
        case E2BIG:
            std::cerr << "错误：输出缓冲区空间不足。" << std::endl;
            break;
        case EILSEQ:
            std::cerr << "错误：输入字符串中有非法或无效的字节序列。" << std::endl;
            break;
        case EINVAL:
            std::cerr << "错误：输入字符串中存在不完整的字节序列。" << std::endl;
            break;
        default:
            std::cerr << "未知错误发生。" << std::endl;
        }
        iconv_close(cd);
        return input; // 返回原始数据
    }

    // 如果有未转换的数据，记录警告
    if (inbytesleft > 0)
    {
        std::cerr << "警告：输入数据未完全转换，剩余 " << inbytesleft << " 字节。" << std::endl;
    }

    iconv_close(cd);

    // 生成转换后的字符串
    std::string converted(outbuf.data(), outbuf.size() - outbytesleft);
    if (converted.empty())
    {
        std::cerr << "警告：转换后的字符串为空，可能输入为空或转换失败。" << std::endl;
    }

    return converted;
}

// 从Content-Type中提取charset
std::string EMLParser::ExtractCharset(const std::string &contentType)
{
    std::regex charsetRegex(R"regex(charset\s*=\s*"?([^";\r\n]+)"?)regex", std::regex::icase);
    std::smatch m;
    if (std::regex_search(contentType, m, charsetRegex))
    {
        std::string charset = m[1].str();
        // 转换为小写
        std::transform(charset.begin(), charset.end(), charset.begin(), ::tolower);
        return charset;
    }
    return "";
}

// 解析邮件头
#include <ctime>
#include <iomanip> // 添加头文件
#include <ctime>
#include <cstring>
#include <cctype>
#include <limits>

// 辅助函数，用于解析数字
int parse_numeric(const char **s, int n) {
    int num = 0;
    for (int i = 0; i < n; ++i) {
        if (**s < '0' || **s > '9') return -1; // 不是数字
        num = num * 10 + (**s - '0');
        (*s)++;
    }
    return num;
}

// 手动实现的 strptime
char* strptime(const char* s, const char* format, struct tm* tm) {
    while (*format) {
        if (*format == '%') {
            format++;
            // 处理不同的格式字符
            switch (*format) {
            case 'Y': // 处理四位数年份
                tm->tm_year = parse_numeric(&s, 4);
                if (tm->tm_year == -1) return nullptr;
                tm->tm_year -= 1900; // 转换为 tm 结构的年份表示
                break;
            case 'm': // 处理月份
                tm->tm_mon = parse_numeric(&s, 2) - 1; // 月份从0开始
                if (tm->tm_mon == -1 || tm->tm_mon > 11) return nullptr;
                break;
            case 'd': // 处理日
                tm->tm_mday = parse_numeric(&s, 2);
                if (tm->tm_mday == -1 || tm->tm_mday > 31) return nullptr;
                break;
            case 'H': // 处理小时
                tm->tm_hour = parse_numeric(&s, 2);
                if (tm->tm_hour == -1 || tm->tm_hour > 23) return nullptr;
                break;
            case 'M': // 处理分钟
                tm->tm_min = parse_numeric(&s, 2);
                if (tm->tm_min == -1 || tm->tm_min > 59) return nullptr;
                break;
            case 'S': // 处理秒
                tm->tm_sec = parse_numeric(&s, 2);
                if (tm->tm_sec == -1 || tm->tm_sec > 59) return nullptr;
                break;
            default:
                // 格式字符不支持
                return nullptr;
            }
            if (!*s) return nullptr; // 解析失败
        } else {
            // 字面值匹配
            if (*s++ != *format) return nullptr;
        }
        format++;
    }
    return const_cast<char*>(s);
}
void EMLParser::parseHeaders()
{
    auto getHeaderField = [&](const std::string &field) -> std::string
    {
        std::regex fieldRegex(field + R"(:\s*(.*))", std::regex::icase);
        std::smatch match;
        if (std::regex_search(m_headers, match, fieldRegex))
        {
            std::string value = match[1].str();
            return DecodeMIME(value);
        }
        return "";
    };

    m_to = getHeaderField("To");
    m_from = getHeaderField("From");
    m_date = getHeaderField("Date");

    // 解析 m_date，转换为 Unix 时间戳
    struct tm tm_date = {};
    std::string formats[] = {
        "%a, %d %b %Y %H:%M:%S %z",    // RFC 2822 格式
        "%a, %d %b %Y %H:%M:%S %Z",    // 带时区字母缩写
        "%d %b %Y %H:%M:%S %z",        // 无星期几
        "%d %b %Y %H:%M:%S %Z",
        "%a %b %d %H:%M:%S %Y",        // C 标准 asctime() 格式
        "%Y-%m-%d %H:%M:%S %z",        // ISO 8601 格式
        // 添加更多格式以适应不同的日期字符串
    };
    bool parsed = false;
    for (const auto& format : formats)
    {
        char* ret = strptime(m_date.c_str(), format.c_str(), &tm_date);
        if (ret != nullptr)
        {
            parsed = true;
            break;
        }
    }

    if (parsed)
    {
        // 将 tm_date 转换为时间戳，使用 timegm() 将 tm 结构视为 GMT 时间
        // 如果您的系统没有 timegm()，可以使用 mktime() 并手动调整时区偏移
        #ifdef _WIN32
            m_unixTime = _mkgmtime(&tm_date);
        #else
            m_unixTime = timegm(&tm_date);
        #endif
    }
    else
    {
        std::cerr << "日期解析失败：" << m_date << std::endl;
        m_unixTime = 0;
    }
}

// 解析邮件体
void EMLParser::parseBody()
{
    // 提取boundary
    std::regex boundaryRegex("boundary=\"([^\"]+)\"", std::regex::icase);
    std::smatch boundaryMatch;
    std::string mainBoundary;
    if (std::regex_search(m_headers, boundaryMatch, boundaryRegex))
    {
        mainBoundary = "--" + boundaryMatch[1].str();
    }
    else
    {
        std::cerr << "无法找到邮件的边界字符串。" << std::endl;
    }

    // 分割邮件体为各个部分
    std::vector<std::string> parts;
    if (!mainBoundary.empty())
    {
        parts = splitParts(m_body, mainBoundary);
    }
    else
    {
        // 无boundary，全部作为一个part
        parts.push_back(m_body);
    }

    // 匹配text部分的正则，考虑多行
    std::regex textPartRegex(
        R"(Content-Type:\s*text/(plain|html)(?:;[^\r\n]*)*(?:\r?\n[ \t]+[^\r\n]*)*\r?\nContent-Transfer-Encoding:\s*(\S+)(?:\r?\n[ \t]+[^\r\n]*)*\r?\n\r?\n([\s\S]*?)(?=------|$))",
        std::regex::icase);

    std::string allText;
    bool foundTextPlain = false;
    bool foundTextHtml = false;
    std::string textPlainContent;
    std::string textHtmlContent;

    for (auto &part : parts)
    {
        size_t phEnd = part.find("\r\n\r\n");
        if (phEnd == std::string::npos)
            phEnd = part.find("\n\n");

        std::string partHeaders, partBody;
        if (phEnd != std::string::npos)
        {
            partHeaders = part.substr(0, phEnd);
            partBody = part.substr(phEnd + ((part[phEnd + 1] == '\n') ? 2 : 4));
        }
        else
        {
            partHeaders = part;
            partBody = "";
        }

        partHeaders = UnfoldHeaders(partHeaders);
        std::string partContent = partHeaders + "\r\n\r\n" + partBody;

        std::smatch m;
        if (std::regex_search(partContent, m, textPartRegex))
        {
            std::string type = m[1].str();     // "plain" 或 "html"
            std::string encoding = m[2].str(); // base64, quoted-printable, 7bit, 8bit等
            std::string content = m[3].str();

            // 提取charset
            std::regex contentTypeRegex(R"regex(charset\s*=\s*"([^";\r\n]+)")regex", std::regex::icase);
            std::smatch ctMatch;
            std::string charset = "utf-8"; // 默认
            if (std::regex_search(partHeaders, ctMatch, contentTypeRegex))
            {
                charset = ctMatch[1].str();
                std::transform(charset.begin(), charset.end(), charset.begin(), ::tolower);
            }

            // 去除内容末尾的换行符
            while (!content.empty() && (content.back() == '\r' || content.back() == '\n'))
                content.pop_back();

            // 对base64数据先清除换行，再解码
            if (encoding == "base64" || encoding == "B" || encoding == "b")
            {
                content.erase(std::remove(content.begin(), content.end(), '\r'), content.end());
                content.erase(std::remove(content.begin(), content.end(), '\n'), content.end());
                content = DecodeBase64(content);
            }
            else if (encoding == "quoted-printable" || encoding == "Q" || encoding == "q")
            {
                content = DecodeQuotedPrintable(content);
            }
            else if (encoding == "7bit" || encoding == "8bit")
            {
                // 无需解码
            }
            else
            {
                std::cerr << "未知的编码方式：" << encoding << std::endl;
            }

            // 字符集转换到UTF-8
            // content = ConvertEncoding(content, charset, "utf-8");

            if (type == "html")
            {
                content = StripHTML(content);
                foundTextHtml = true;
                textHtmlContent += content + "\n";
            }
            else
            {
                // type == "plain"
                foundTextPlain = true;
                textPlainContent += content + "\n";
            }
        }
    }

    // multipart/alternative中，如果有text/plain就用text/plain，否则用text/html
    if (foundTextPlain)
    {
        m_textContent = textPlainContent;
    }
    else if (foundTextHtml)
    {
        m_textContent = textHtmlContent;
    }
}

// 分割邮件体为各个部分
std::vector<std::string> EMLParser::splitParts(const std::string &body, const std::string &boundary)
{
    std::vector<std::string> parts;
    size_t pos = 0;
    while (true)
    {
        size_t boundaryPos = body.find(boundary, pos);
        if (boundaryPos == std::string::npos)
            break;
        size_t partStart = boundaryPos + boundary.length();
        // 检查结束标记
        if (body.compare(boundaryPos, boundary.length() + 2, boundary + "--") == 0)
            break;
        // 跳过可能的换行
        if (body.compare(partStart, 2, "\r\n") == 0)
            partStart += 2;
        else if (body.compare(partStart, 1, "\n") == 0)
            partStart += 1;

        size_t nextBoundary = body.find(boundary, partStart);
        if (nextBoundary == std::string::npos)
            nextBoundary = body.length();

        std::string part = body.substr(partStart, nextBoundary - partStart);
        parts.push_back(part);
        pos = nextBoundary;
    }
    return parts;
}


int main()
{
    std::string filename = QDir::currentPath().toStdString()+"/mails/150.eml"; // 请替换为您的EML文件路径
    EMLParser parser(filename);
    if (parser.parse())
    {
        // 创建 JSON 对象（示例，可以单独调用 getTo()、getFrom()、getDate()、getTextContent()）
        std::cout << "{\n";
        std::cout << "  \"from\": \"" << escapeJsonString(parser.getFrom()) << "\",\n";
        std::cout << "  \"time\": " << parser.getUnixTime() << ",\n";
        std::cout << "  \"textcontent\": \"" << escapeJsonString(parser.getTextContent()) << "\"\n";
        std::cout << "}" << std::endl;
    }
    else
    {
        std::cerr << "解析邮件失败。" << std::endl;
    }
    return 0;
}
