#include "logger.h"

namespace vah {

Logger& Logger::instance() {
    static Logger inst;
    return inst;
}

void Logger::begin() {
    if (!psramBuf_) {
#ifdef BOARD_HAS_PSRAM
        psramBuf_ = (char*)ps_malloc(kLogBufferSize);
        if (psramBuf_) {
            VAH_LOG_I("LOG", "logger buffer allocated from PSRAM (%u B)", (unsigned)kLogBufferSize);
        } else {
            VAH_LOG_W("LOG", "ps_malloc failed; falling back to internal heap");
        }
#endif
        if (!psramBuf_) {
            psramBuf_ = (char*)malloc(kLogBufferSize);
        }
    }
}

void Logger::setLevel(LogLevel lvl) {
    level_ = lvl;
}

void Logger::recordRequest(const char *path) {
    ++reqCount_;
    if (path) {
        strncpy(lastPath_, path, sizeof(lastPath_) - 1);
        lastPath_[sizeof(lastPath_) - 1] = '\0';
    } else {
        lastPath_[0] = '\0';
    }
}

static const char* levelTag(LogLevel l) {
    switch (l) {
        case LOG_ERROR:   return "E";
        case LOG_WARN:    return "W";
        case LOG_INFO:    return "I";
        case LOG_DEBUG:   return "D";
        case LOG_VERBOSE: return "V";
        default:          return "?";
    }
}

void Logger::logf(LogLevel lvl, const char *tag, const char *fmt, ...) {
    if (lvl > level_ || !psramBuf_) return;

    uint32_t ms = millis();
    int n = snprintf(psramBuf_, kLogBufferSize, "[%8u.%03u][%s][%s] ",
                     (unsigned)(ms / 1000u), (unsigned)(ms % 1000u),
                     levelTag(lvl), tag ? tag : "");
    if (n < 0 || n >= (int)kLogBufferSize) n = 0;

    va_list ap;
    va_start(ap, fmt);
    int m = vsnprintf(psramBuf_ + n, kLogBufferSize - n, fmt, ap);
    va_end(ap);
    if (m < 0) m = 0;

    // Append newline if not already present
    size_t total = (size_t)n + (size_t)m;
    if (total >= kLogBufferSize) total = kLogBufferSize - 1;
    if (total > 0 && psramBuf_[total - 1] != '\n') {
        if (total + 1 < kLogBufferSize) {
            psramBuf_[total++] = '\n';
            psramBuf_[total]   = '\0';
        }
    }

    Serial.print(psramBuf_);
}

}  // namespace vah
