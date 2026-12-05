#include <stdexcept>

#include "versioner.hpp"

Version::Version(int release, int major, int minor) : release{ release }, major{ major }, minor{ minor } {}
Version::Version(const std::string& raw, char divider) {
    release = getReleaseFromRaw(raw, divider);
    major = getMajorFromRaw(raw, divider);
    minor = getMinorFromRaw(raw, divider);
}

std::string Version::getRaw(char divider) const {
    return std::to_string(release) + divider + std::to_string(major) + divider + std::to_string(minor);
}

int Version::getReleaseFromRaw(std::string raw, char divider) {
    std::string release = raw.substr(0, raw.find(divider, 0));
    try {
        return std::stoi(release);
    } catch (std::invalid_argument) {
        return -1;
    }
}
int Version::getMajorFromRaw(std::string raw, char divider) {
    size_t startingPos = raw.find(divider, 0) + 1;
    std::string major = raw.substr(startingPos, raw.find(divider, startingPos) - startingPos);
    try {
        return std::stoi(major);
    } catch (std::invalid_argument) {
        return -1;
    }
}
int Version::getMinorFromRaw(std::string raw, char divider) {
    size_t startingPos = raw.find(divider, 0) + 1;
    startingPos = raw.find(divider, startingPos) + 1;
    std::string minor = raw.substr(startingPos, raw.size() - startingPos);
    try {
        return std::stoi(minor);
    } catch (std::invalid_argument) {
        return -1;
    }
}

bool Version::operator == (const Version& version) const {
    return release == version.release && major == version.major && minor == version.minor;
}
bool Version::operator != (const Version& version) const {
    return release != version.release || major != version.major || minor != version.minor;
}
bool Version::operator > (const Version& version) const {
    if (release > version.release) {
        return true;
    }
    if (major > version.major) {
        return release >= version.release;
    }
    if (minor > version.minor) {
        return release >= version.release && major >= version.major;
    }
    return false;
}
bool Version::operator < (const Version& version) const {
    if (release < version.release) {
        return true;
    }
    if (major < version.major) {
        return release <= version.release;
    }
    if (minor < version.minor) {
        return release <= version.release && major <= version.major;
    }
    return false;
}
bool Version::operator >= (const Version& version) const {
    return (*this) > version || (*this) == version;
}
bool Version::operator <= (const Version& version) const {
    return (*this) < version || (*this) == version;
}