#ifndef LOGGER_H
#define LOGGER_H

#include "uci.h"
#include <string>


namespace Kojiro{

enum {LOG, INFO, ERROR};

class MyDebugger
{
    private:
        bool m_debug;

    public:
        MyDebugger();
        void setDebug(bool debug);
        void logIt(const std::string message, int type);
		std::string getCurrentDateTime(std::string s);
};

class Logger {
public:
    static void init(const std::string& logFile);
    static void info(const std::string& message);
    static void error(const std::string& message);
    static void log(const std::string& message);
    static void setDebug(bool debug);

private:
    static bool m_debug;
    static std::string m_logFile;
    static void write(const std::string& message, const std::string& type);
    static std::string getCurrentDateTime(const std::string& format);
};

extern MyDebugger logger;
}

#endif