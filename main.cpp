#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <unordered_map>
#include <iomanip>
#include <ctime>


struct LogEntry {
    std::string remote_addr;
    std::string local_time;
    std::string request;
    std::string status;
    std::string bytes_send;
    LogEntry(std::string remote_addr = "", std::string local_time = "", std::string request = "",
    std::string status = "", std::string bytes_send = "") :
    remote_addr(remote_addr), local_time(local_time), request(request), status(status), bytes_send(bytes_send){}
};

std::vector<std::string> split(const std::string& str, char separator) {
    std::vector<std::string> substrings;
    std::string substr;
    std::istringstream stream(str);
    while (std::getline(stream, substr, separator)) {
        substrings.push_back(substr);
    }
    return substrings;
}

time_t parseTime(const std::string& timeStr) {
    std::tm tm = {};
    std::istringstream ss(timeStr);
    ss >> std::get_time(&tm, "%d/%b/%Y:%H:%M:%S");
    if (ss.fail()) {
        return -1;
    } else {
        time_t time = mktime(&tm);
        return time;
    }
}

LogEntry ParseOfLog(const std::string& log) {
    LogEntry result;
    int count = std::count(log.begin(), log.end(), '"');
    if (count <=  2) {
        std::vector<std::string> split_log = split(log, ' ');
        result.remote_addr = split_log[0];
        result.local_time = split_log[3].substr(1) + " " + split_log[4].substr(0, split_log[4].size()-1);
        if (split_log.size() < 10) {
            result.request = split_log[6][split_log[6].size()-1];
            result.status = split_log[7];
            if (split_log[8] != "-") {
                result.bytes_send = split_log[8];
            }
        } else {
            result.request = split_log[5].substr(1) + " " + split_log[6] + " " + split_log[7].substr(0, split_log[7].size()-1);
            result.status = split_log[8];
            if (split_log[9] != "-") {
                result.bytes_send = split_log[9];
            }
        }
    }
    return result;
}

bool From_time(std::string line, std::string fromTimeValueStr) {
    time_t fromTimeValue = std::stoll(fromTimeValueStr);
    LogEntry result = ParseOfLog(line);
    time_t local_time = parseTime(result.local_time);
    if (local_time >= fromTimeValue) {
        return true;
    }
    return false;
}

bool To_time(std::string line, std::string toTimeValueStr) {
    time_t toTimeValue = std::stoll(toTimeValueStr);
    LogEntry result = ParseOfLog(line);
    time_t local_time = parseTime(result.local_time);
    if (local_time <= toTimeValue) {
        return true;
    }
    return false;
}

bool isError5XX(const std::string& log) {
    LogEntry result = ParseOfLog(log);
    std::string status = result.status;
    if (status.length() == 3 && status[0] == '5') {
        return true;
    }
    return false;
}

void Print(std::string fromTimeValue, std::string toTimeValue, std::ostringstream& stream, std::string line) {
    if (isError5XX(line) && From_time(line, fromTimeValue) && To_time(line, toTimeValue)) {
        stream << line << std::endl;
    }
}

bool sortReverse(const std::pair<std::string, int>& a, const std::pair<std::string, int>& b) {
    return a.second > b.second;
}

void Stats(std::string fromTimeValue, std::string toTimeValue, std::ifstream& logFile, const std::string& n) {
    logFile.clear();
    logFile.seekg(0, std::ios::beg);
    std::unordered_map<std::string, int> statsMap;
    std::string line;
    while (std::getline(logFile, line)) {
        if (!From_time(line, fromTimeValue)) {
            continue;
        }
        if (!To_time(line, toTimeValue)) {
            continue;
        }
        LogEntry log = ParseOfLog(line);
        if (statsMap.find(log.request) != statsMap.end()) {
            statsMap[log.request]++;
        }
        else {
            statsMap.insert({log.request, 1});
        }
    }
    int N = std::stoi(n);
    std::vector<std::pair<std::string, int>> statsVec(statsMap.begin(), statsMap.end());
    std::sort(statsVec.begin(), statsVec.end(), sortReverse);
    for (int i = 0; i < N; i++) {
        std::cout << i+1 << " " << statsVec[i].first << std::endl;
    }
}

void Window (std::string fromTimeValue, std::string toTimeValue, std::ifstream& logFile, const std::string& windowT) {
    logFile.clear();
    logFile.seekg(0, std::ios::beg);
    std::string line;
    std::vector<std::pair<time_t, std::string>> times;
    //std::cout << "windowT" << std::endl;
    int t = std::stoll(windowT);
    if (t != 0) {
        while (std::getline(logFile, line)) {
            if (!From_time(line, fromTimeValue)) {
                continue;
            }
            if (!To_time(line, toTimeValue)) {
                continue;
            }
            LogEntry log = ParseOfLog(line);
            time_t localTime = parseTime(log.local_time);
            times.push_back({localTime, line});
        }
    }
    int mx = 0;
    int left = 0;
    int best_left = 0;
    int best_right = 0;
    for (int right = 0; right < times.size(); right++) {
        while ((times[right].first - times[left].first) > t) {
            left++;
        }
        if ((right - left + 1) > mx) {
            mx = right - left + 1;
            best_left = left;
            best_right = right;
        }
    }
    for (int i = best_left; i <= best_right; i++) {
        std::cout << times[i].second << std::endl;
    }
}

int main(int argc, char* argv[]) {
    bool path = false;
    bool print = false;
    bool stats = false;
    std::string statsN = "10";
    bool window = false;
    std::string windowT = "0";
    std::string fromTimeValue = "-1";
    std::string toTimeValue = "9223372036854775805";
    std::string output;
    std::string input;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg.compare(0, 2, "-o") == 0 && arg.size() == 2) {
            path = true;
            output = argv[i+1];
        } else if (arg.compare(0, 9, "--output=") == 0) {
            path = true;
            output = arg.substr(9);
        } else if (arg == "-p" || arg == "--print") {
            print = true;
        } else if (arg.compare(0, 2, "-s") == 0 && arg.size() == 2) {
            stats = true;
            statsN = argv[i+1];
        } else if (arg.compare(0, 8, "--stats=") == 0) {
            stats = true;
            statsN = arg.substr(8);
        } else if (arg.compare(0, 2, "-w") == 0 && arg.size() == 2) {
            window = true;
            windowT = argv[i+1];
        } else if (arg.compare(0, 9, "--window=") == 0) {
            window = true;
            windowT = arg.substr(9);
        } else if (arg.compare(0, 7, "--from=") == 0) {
            fromTimeValue = arg.substr(7);
        } else if (arg.compare(0, 5, "--to=") == 0) {
            toTimeValue = arg.substr(5);
        }
        else if (arg.size() >= 4 && arg.substr(arg.size() - 4) == ".log"){
            input = arg;
        }
    }
    if (input.size() == 0) {
        std::cout << "No input file given" << std::endl;
        return 2;
    }

    std::ifstream logFile(&input[0]);
    if (!logFile.is_open()) {
        std::cout << "Failed to open log file" << std::endl;
    }
    /*
    if (!fromTimeValue.size() == 0) {
        std::string fromTimeValueNot;
        if (fromTimeValue.size() == 0) {
            logFile.clear();
            logFile.seekg(0, std::ios::beg);
            std::string strr;
            std::getline(logFile, strr);
            LogEntry strLog = ParseOfLog(strr);
            fromTimeValueNot = strLog.local_time;
            logFile.clear();
            logFile.seekg(0, std::ios::beg);
        }
        time_t t1 = parseTime(fromTimeValueNot);
        fromTimeValue = std::to_string(t1);
        logFile.clear();
        logFile.seekg(0, std::ios::beg);
    }
    if (toTimeValue.size() == 0) {
        std::string toTimeValueNot;
        if (toTimeValue.size() == 0) {
            logFile.clear();
            logFile.seekg(0, std::ios::beg);
            std::string strr;
            std::string strLast;
            while (std::getline(logFile, strr)) {
                strLast = strr;
            }
            LogEntry strLog = ParseOfLog(strLast);
            toTimeValueNot = strLog.local_time;
        }
        time_t t2 = parseTime(toTimeValueNot);
        toTimeValue = std::to_string(t2);
        logFile.clear();
        logFile.seekg(0, std::ios::beg);
    }
    */
    std::ostringstream stream;
    std::string line;
    while (std::getline(logFile, line)) {
        Print(fromTimeValue, toTimeValue, stream, line);
    }

    if (print) {
        std::cout << "Print:" << std::endl;
        std::cout << stream.str() << std::endl;
    }
    if (path) {
        std::ofstream outFile(output);
        if (!outFile.is_open()) {
            std::cout << "Failed to open output file" << std::endl;
        }
        outFile << stream.str() << std::endl;
        outFile.close();
    }
    if (stats) {
        std::cout << "Stats:" << std::endl;
        Stats(fromTimeValue, toTimeValue, logFile, statsN);
    }
    if (window) {
        std::cout << "Window:" << std::endl;
        Window(fromTimeValue, toTimeValue, logFile, windowT);
    }
    return 0;
}