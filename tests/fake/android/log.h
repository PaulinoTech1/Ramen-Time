#pragma once
inline constexpr int ANDROID_LOG_INFO = 4;
inline constexpr int ANDROID_LOG_ERROR = 6;
inline int __android_log_print(int, const char *, const char *, ...) { return 0; }
inline int __android_log_write(int, const char *, const char *) { return 0; }
