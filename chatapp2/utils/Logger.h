#pragma once
#include <iostream>
#include <fstream>
#include <mutex>
#include <string>
#include <chrono>
#include <ctime>

class Logger {
    std::mutex mtx;
    std::ofstream logfile;
public:
    Logger(const std::string& filename) {
        logfile.open(filename, std::ios::app);
    }
    ~Logger() {
        if (logfile.is_open()) logfile.close();
    }
    void log(const std::string& msg) {
        std::lock_guard<std::mutex> lock(mtx);
        auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        logfile << std::ctime(&now) << ": " << msg << std::endl;
        logfile.flush();
    }
};
