#include "logger.hpp"

#include <iomanip>
#include <chrono>

void Logger::logPure(MessageType mesType, const std::string& asName, const std::string& message, std::ostream* out, int objectID) {
    auto now = std::chrono::system_clock::now();
    std::time_t now_time_t = std::chrono::system_clock::to_time_t(now);
    std::tm* now_tm = std::localtime(&now_time_t);
    
    if (objectID != -1) {
        *out << messageTypeColors[mesType] << "[" << std::put_time(now_tm, "%H:%M:%S") << "]["
            << messageTypeNames[mesType] << "]::[" << asName << objectID << "]: " << message << "\033[0m" << '\n';
    } else {
        *out << messageTypeColors[mesType] << "[" << std::put_time(now_tm, "%H:%M:%S") << "]["
            << messageTypeNames[mesType] << "]::[" << asName << "]: " << message << "\033[0m" << '\n';
    }
}

void Logger::setGlobalOutput(std::ostream& output) {
    globalOutput = &output;
}

Logger::Logger() : name{ "Default" } {}
Logger::Logger(const std::string& setName, bool setAsDisabled) : name{ setName }, outpuDisabled{ setAsDisabled } {}

void Logger::setMesTypeEnaible(MessageType mesType, bool enaible) {
    mesTypeEnaible[mesType] = enaible;
}

void Logger::logMessage(MessageType mesType, const std::string& message, int objectID) {
    if (!outpuDisabled && mesTypeEnaible[mesType]) {
        logPure(mesType, name, message, globalOutput, objectID);
    }
}