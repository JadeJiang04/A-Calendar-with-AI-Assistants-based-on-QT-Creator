#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <json.hpp>
#include <QDir>

using json = nlohmann::json;

// 函数声明
std::vector<std::string> read_and_split_input(const std::string& input_file);
bool parse_json_blocks(const std::vector<std::string>& blocks, std::vector<std::string>& events);
void save_events(const std::vector<std::string>& events, const std::string& output_file);

int converting() {
    std::string input_filename = QDir::currentPath().toStdString()+"/functions.txt"; // 输入文件路径
    std::string output_filename = QDir::currentPath().toStdString()+"/events.txt"; // 输出文件路径

    // 读取并分割输入文件
    std::vector<std::string> blocks = read_and_split_input(input_filename);
    if (blocks.empty()) {
        std::cout << "输入文件为空或无法读取。" << std::endl;
        return 1;
    }

    // 解析 JSON 块并提取事件信息
    std::vector<std::string> events;
    if (!parse_json_blocks(blocks, events)) {
        std::cout << "解析 JSON 块时发生错误。" << std::endl;
        return 1;
    }

    // 保存事件信息到输出文件
    save_events(events, output_filename);
    std::cout << "事件已成功保存到 " << output_filename << std::endl;

    return 0;
}

std::vector<std::string> read_and_split_input(const std::string& input_file) {
    std::vector<std::string> blocks;
    std::ifstream fin(input_file);
    if (!fin.is_open()) {
        std::cout << "无法打开输入文件。" << std::endl;
        return blocks;
    }

    std::stringstream buffer;
    buffer << fin.rdbuf();
    std::string content = buffer.str();
    fin.close();

    // 按两个换行符分割多个 JSON 对象
    std::stringstream ss(content);
    std::string line;
    std::string block;
    while (std::getline(ss, line)) {
        if (line.empty()) {
            if (!block.empty()) {
                blocks.push_back(block);
                block.clear();
            }
        }
        else {
            block += line + "\n";
        }
    }
    if (!block.empty()) {
        blocks.push_back(block);
    }

    return blocks;
}

bool parse_json_blocks(const std::vector<std::string>& blocks, std::vector<std::string>& events) {
    for (const auto& block : blocks) {
        if (block.empty()) continue; // 跳过空块

        try {
            json event_data = json::parse(block);
            std::string name = event_data.value("name", "未命名事件");
            json arguments = event_data.value("arguments", json::object());

            std::string start_time = arguments.value("start_time", "未知开始时间");
            std::string end_time = arguments.value("end_time", "未知结束时间");
            std::string location = arguments.value("location", "未知地点");
            std::string note = arguments.value("note", "无备注");

            // 组装事件内容
            std::string event_text = "事件名称: " + name + "\n"
                + "开始时间: " + start_time + "\n"
                + "结束时间: " + end_time + "\n"
                + "事件地点: " + location + "\n"
                + "事件备注: " + note + "\n";

            events.push_back(event_text);
        }
        catch (json::parse_error& e) {
            std::cerr << "解析错误，跳过该块: " << block << "\n错误信息: " << e.what() << std::endl;
            continue;
        }
    }
    return true;
}

void save_events(const std::vector<std::string>& events, const std::string& output_file) {
    std::ofstream fout(output_file);
    if (!fout.is_open()) {
        std::cout << "无法打开输出文件。" << std::endl;
        return;
    }

    for (const auto& event : events) {
        fout << event << "\n";
    }

    fout.close();
}
