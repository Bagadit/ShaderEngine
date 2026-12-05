#ifndef CONFIG_LOADER_HPP
#define CONFIG_LOADER_HPP

#include <string>
#include <json.hpp>

#include "..\..\utils\logger.hpp"
#include "..\..\utils\versioner.hpp"

using nlohmann::json;

class Config {
private:
    json data;

public:
    inline static Logger logger{ "Config" };

    Version version{ 0, 0, 0};

    bool load(std::string configPath) {
        logger.logMessage(Logger::INFO, "Opening file");
        std::ifstream configFile(configPath, std::ios::in);
        if (configFile.is_open()) {
            try {
                data = json::parse(configFile);
            } catch(nlohmann::json_abi_v3_12_0::detail::parse_error) {
                logger.logMessage(Logger::ERROR, "Parse error");
                return 0;
            }
            configFile.close();
        } else {
            logger.logMessage(Logger::ERROR, "File " + configPath + " not opened");
            return 0;
        }
        logger.logMessage(Logger::INFO, "File successfuly loaded");

        version = Version(getOrDefault<std::string>("configVersion", "0.1.0"), '.');

        logger.logMessage(Logger::INFOI, "Config version is " + version.getRaw('.'));

        return 1;
    }

    //define method logic in .hpp because template does not work properly in separeted .cpp file =(
    template<class T>
    T getOrDefault(const std::string& valueName, T defaultValue, bool warnIfDefault = true) {
        if (!data[valueName].is_null()) {
            try {
                T temp = data[valueName];
                return temp;
            } catch(nlohmann::json_abi_v3_12_0::detail::type_error) {
                logger.logMessage(Logger::WARNING, "Term \"" + valueName + "\" has wrong type, set by default");
                return defaultValue;
            }
        } else {
            if (warnIfDefault) {
                logger.logMessage(Logger::WARNING, "Term \"" + valueName + "\" not found, set by default");
            }
            return defaultValue;
        }
    }
};

#endif