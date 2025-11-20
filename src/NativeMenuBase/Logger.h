#pragma once
// From https://medium.com/@ryan_forrester_/c-file-handling-with-fstream-a-complete-guide-a4ebcc294bd0
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <ctime>
#include <iomanip>
// #include "log.h"

class Logger {
public:
	enum Level {
		L_TRACE,
		L_DEBUG,
		L_INFO,
		L_WARNING,
		L_ERROR
	};

private:
	Level logLevel = L_INFO;
	std::ofstream logFile;
	static std::string currentTimestamp() {
		auto now = std::time(nullptr);
#pragma warning(disable : 4996)
		auto tm = *std::localtime(&now);
#pragma warning(default : 4996)
		std::ostringstream oss;
		oss << std::put_time(&tm, "%H:%M:%S");
		return oss.str();
	}

	static std::string putPrefix() {
		return "[" + currentTimestamp() + "] ";
	}

public:
	Logger(const std::string& filename, Level level) {
		logLevel = level;
		logFile.open(filename);
		if (!logFile.is_open()) {
			// throw std::runtime_error("Could not open log file: " + filename);
		} else {
			logFile << putPrefix() << "LOG STARTED" << std::endl;
		}
	}

	~Logger() {
		if (logFile.is_open()) {
			logFile << putPrefix() << "LOG DESTRUCT" << std::endl;
			logFile.close();
		}
	}
	template <typename... T>
	void log(Level level, T&&... message) {
		if (level < logLevel) return;
		if (!logFile.is_open()) return;

		std::string levelStr;
		switch (level) {
			case L_TRACE:
				levelStr = "TRACE";
				break;
			case L_DEBUG:
				levelStr = "DEBUG";
				break;
			case L_INFO:
				levelStr = "INFO";
				break;
			case L_WARNING:
				levelStr = "WARNING";
				break;
			case L_ERROR:
				levelStr = "ERROR";
				break;
		}

		// From https://stackoverflow.com/a/29326744
		logFile << putPrefix() << std::setw(7) << std::left << levelStr << " : ";
		(logFile << ... << message) << std::endl;
	}

	template <typename... T>
	void print(T&&... message) {
		(logFile << ... << message) << std::endl;
	}
};