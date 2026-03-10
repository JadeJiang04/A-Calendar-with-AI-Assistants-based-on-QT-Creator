#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <regex>
#include <filesystem>
#include <ctime>
#include <QDir>

using namespace std;

// ���幫��ṹ��
struct Announcement {
    string title;
    string posted_on_str; // ԭʼ�����ַ���
    tm posted_on;         // ����������ڽṹ
    string content;
    string posted_by;
};

// ��������
vector<Announcement> parse_announcements(const string& file_path);
vector<Announcement> filter_recent_announcements(const vector<Announcement>& announcements, int months);
void save_announcements(const vector<Announcement>& announcements, const string& output_path);
bool parse_date(const string& date_str, tm& tm_struct);
bool is_recent(const tm& posted_on, int months);

int first_process() {
    string input_file = QDir::currentPath().toStdString()+"/announcements.txt"; // 输入文件路径
    string output_file = QDir::currentPath().toStdString()+"/processed_announcements.txt"; // 输出文件路径

    // ��������ļ��Ƿ����
    if (!filesystem::exists(input_file)) {
        cout << "�����ļ� " << input_file << " �����ڡ������ļ�·����" << endl;
        return 1;
    }

    // ��������
    vector<Announcement> announcements = parse_announcements(input_file);
    cout << "�������� " << announcements.size() << " �����档" << endl;

    // ɸѡ���һ���µĹ���
    vector<Announcement> recent_announcements = filter_recent_announcements(announcements, 1);
    cout << "ɸѡ�� " << recent_announcements.size() << " �����һ�����ڵĹ��档" << endl;

    // ���浽�ļ�
    save_announcements(recent_announcements, output_file);

    return 0;
}

vector<Announcement> parse_announcements(const string& file_path) {
    vector<Announcement> parsed_announcements;
    ifstream fin(file_path);
    if (!fin.is_open()) {
        cout << "�޷��������ļ���" << endl;
        return parsed_announcements;
    }

    stringstream buffer;
    buffer << fin.rdbuf();
    string content = buffer.str();
    fin.close();

    // ʹ���������ʽ����Title:���ָ��
    regex re_split(R"((\n|^)Title:\s)");
    sregex_token_iterator iter(content.begin(), content.end(), re_split, -1);
    sregex_token_iterator end;

    while (iter != end) {
        string announcement = *iter++;
        // ȥ����ͷ�Ļ��з�
        if (!announcement.empty() && announcement[0] == '\n') {
            announcement.erase(0, 1);
        }

        // �����չ���
        if (announcement.empty()) continue;

        Announcement ann;
        // ��ȡ����
        smatch title_match;
        if (regex_search(announcement, title_match, regex(R"(Title:\s*(.+)(\n|$))"))) {
            ann.title = title_match[1];
        }
        else {
            cout << "�����ʽ�������������ù��档" << endl;
            continue;
        }

        // ��ȡ����ʱ��
        smatch posted_on_match;
        if (regex_search(announcement, posted_on_match, regex(R"(Posted on:\s*(.+)(\n|$))"))) {
            string posted_on_str = posted_on_match[1];
            ann.posted_on_str = posted_on_str;
            if (!parse_date(posted_on_str, ann.posted_on)) {
                cout << "�޷��������ڸ�ʽ: " << posted_on_str << endl;
                continue; // �����޷������Ĺ���
            }
        }
        else {
            cout << "�����ʽ�������������ù��档" << endl;
            continue;
        }

        // ��ȡ����
        smatch content_match;
        if (regex_search(announcement, content_match, regex(R"(Content:\s*(.+)(\n|$))"), regex_constants::match_continuous)) {
            ann.content = content_match[1];
        }
        else {
            cout << "�����ʽ�������������ù��档" << endl;
            continue;
        }

        // ��ȡ������
        smatch posted_by_match;
        if (regex_search(announcement, posted_by_match, regex(R"(Posted by:\s*(.+)(\n|$))"))) {
            ann.posted_by = posted_by_match[1];
        }
        else {
            cout << "�����ʽ�������������ù��档" << endl;
            continue;
        }

        parsed_announcements.push_back(ann);
    }

    return parsed_announcements;
}

bool parse_date(const string& date_str, tm& tm_struct) {
    // ���Խ��������ڼ���ʱ�������ڸ�ʽ
    string format1 = "%A, %B %d, %Y %I:%M:%S %p %Z"; // �����ڼ���ʱ���ĸ�ʽ
    // ���Խ����������ڼ���ʱ���ĸ�ʽ
    string format2 = "%B %d, %Y %I:%M:%S %p";        // �������ڼ���ʱ���ĸ�ʽ

    stringstream ss(date_str);
    ss >> get_time(&tm_struct, format1.c_str());
    if (!ss.fail()) {
        return true;
    }

    ss.clear();
    ss.str(date_str);
    ss >> get_time(&tm_struct, format2.c_str());
    if (!ss.fail()) {
        return true;
    }

    return false;
}

vector<Announcement> filter_recent_announcements(const vector<Announcement>& announcements, int months) {
    vector<Announcement> filtered;
    time_t now = time(nullptr);
    tm current_tm;
    localtime_s(&current_tm,&now);

    // ����һ���µ��������򻯴�����
    const int seconds_per_day = 86400;
    const int days_per_month = 30;
    time_t one_month_ago = now - (seconds_per_day * days_per_month * months);

    for (const auto& ann : announcements) {
        time_t posted_time = mktime(const_cast<tm*>(&(ann.posted_on)));
        if (posted_time >= one_month_ago) {
            filtered.push_back(ann);
        }
    }

    return filtered;
}

void save_announcements(const vector<Announcement>& announcements, const string& output_path) {
    ofstream fout(output_path);
    if (!fout.is_open()) {
        cout << "�޷�������ļ���" << endl;
        return;
    }

    for (const auto& ann : announcements) {
        fout << "Title:\t\t\t\t" << ann.title << "\n";
        fout << "Posted on:\t\t" << ann.posted_on_str << "\n";
        fout << "Content:\t\t" << ann.content << "\n\n"; // ÿ������֮�����ӿ���
    }

    fout.close();
    cout << "ɸѡ��Ĺ����ѱ��浽 " << output_path << endl;
}
