#ifndef LOGGER_HPP
#define LOGGER_HPP

#include <sstream>
#include <iostream>

class Logger {
public: enum MessageType{ INFOI, INFO, WARNING, ERROR, DEBUG0, DEBUG1, DEBUG2 };

private:
    inline static const std::string messageTypeNames[7]{"INFO", "INFO", "WARNING", "ERROR", "DEBUG", "DEBUG", "DEBUG" };
    inline static const std::string messageTypeColors[7]{ "\033[36m", "\033[0m", "\033[33m", "\033[31m", "\033[34m", "\033[34m", "\033[34m" };

    inline static std::ostream* globalOutput{ &std::cout };

    static void logPure(MessageType mesType, const std::string& asName, const std::string& message, std::ostream* out, int objectID);

    const std::string name;
    bool outpuDisabled{};
    bool mesTypeEnaible[7]{ true, true, true, true, false, false, false };

public:
    static void setGlobalOutput(std::ostream& output);

    Logger();
    Logger(const std::string& setName, bool setAsDisabled = false);

    void setMesTypeEnaible(MessageType mesType, bool enaible);
    void logMessage(MessageType mesType, const std::string& message, int objectID = -1);
};

#endif