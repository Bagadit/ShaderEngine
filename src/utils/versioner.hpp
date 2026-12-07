#ifndef VERSIONER_HPP
#define VERSIONER_HPP

#include <string>

/*
    store version in three numbers
    can compare two versions with operators
*/

class Version {
public:
    int release;    //to major
    int major;      //to minor
    int minor;      //to patch

    Version(int release, int major, int minor);
    Version(const std::string& raw, char divider);

    //assemble vesion numbers to string
    std::string getRaw(char divider = '.') const;

    //axtract version number from string
    static int getReleaseFromRaw(std::string raw, char divider);
    static int getMajorFromRaw(std::string raw, char divider);
    static int getMinorFromRaw(std::string raw, char divider);

    bool operator == (const Version& version) const;
    bool operator != (const Version& version) const;
    bool operator > (const Version& version) const;
    bool operator < (const Version& version) const;
    bool operator >= (const Version& version) const;
    bool operator <= (const Version& version) const;
};

#endif
