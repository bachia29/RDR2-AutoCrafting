#pragma once
#include <fstream>
#include <windows.h>

// Allocate a console be used for debugging purposes
// BE SURE TO SET THIS TO 0 FOR RELEASE BUILDS
#define ENABLE_LOGGING 0

#if ENABLE_LOGGING
std::ofstream logFile;
// Print stuff to the standard console
#define LOG(...) logFile , __VA_ARGS__ , std::endl
#define LOG_INFO(...) LOG("[INFO]: " __VA_ARGS__)
#define LOG_ERROR(...) LOG("[ERROR]: ", __VA_ARGS__)
#define LOG_WARN(...) LOG("[WARNING]: ", __VA_ARGS__)
#define LOG_INFO_SCRIPT(...) LOG("[INFO]: ", __VA_ARGS__);

// Borrowed from https://stackoverflow.com/a/29326744
template <typename T>
inline std::ostream& operator,(std::ostream& out, const T& t) {
	out << t;
	return out;
}
//overloaded version to handle all those special std::endl and others...
inline std::ostream& operator,(std::ostream& out, std::ostream& (*f)(std::ostream&)) {
	out << f;
	return out;
}
#else
// Dummy PRINTs
#define LOG(...)
#define LOG_INFO(...)
#define LOG_ERROR(...)
#define LOG_WARN(...)
#endif //ENABLE_LOGGING

#pragma once
