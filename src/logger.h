// Lightweight leveled logger. PSRAM-backed buffer to avoid fragmenting
// internal heap when verbose logging is enabled.
#pragma once

#include <Arduino.h>
#include "config.h"

namespace vah {

enum LogLevel : uint8_t {
    LOG_NONE    = 0,
    LOG_ERROR   = 1,
    LOG_WARN    = 2,
    LOG_INFO    = 3,
    LOG_DEBUG   = 4,
    LOG_VERBOSE = 5
};

class Logger {
public:
    static Logger& instance();

    void begin();                                          // allocates PSRAM buffer
    void setLevel(LogLevel lvl);
    LogLevel level() const { return level_; }

    void logf(LogLevel lvl, const char *tag, const char *fmt, ...);

    // Diagnostics counters (read by /diag JSON)
    uint32_t    requestCount() const { return reqCount_; }
    const char* lastPath()     const { return lastPath_; }
    void        recordRequest(const char *path);

private:
    Logger() = default;
    char*        psramBuf_ = nullptr;    // allocated from PSRAM if available
    LogLevel     level_     = (LogLevel)VAH_LOG_DEFAULT_LEVEL;
    volatile uint32_t reqCount_ = 0;
    char         lastPath_[64] = {0};
};

// ---- Convenience macros -------------------------------------------------
#define VAH_LOG_E(tag, ...)  ::vah::Logger::instance().logf(::vah::LOG_ERROR,   tag, __VA_ARGS__)
#define VAH_LOG_W(tag, ...)  ::vah::Logger::instance().logf(::vah::LOG_WARN,    tag, __VA_ARGS__)
#define VAH_LOG_I(tag, ...)  ::vah::Logger::instance().logf(::vah::LOG_INFO,    tag, __VA_ARGS__)
#define VAH_LOG_D(tag, ...)  ::vah::Logger::instance().logf(::vah::LOG_DEBUG,   tag, __VA_ARGS__)
#define VAH_LOG_V(tag, ...)  ::vah::Logger::instance().logf(::vah::LOG_VERBOSE, tag, __VA_ARGS__)

}  // namespace vah
