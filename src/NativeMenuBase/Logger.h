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
   private:
	std::ofstream logFile;
	std::string currentTimestamp() {
		auto now = std::time(nullptr);
		auto tm = *std::localtime(&now);
		std::ostringstream oss;
		oss << std::put_time(&tm, "%H:%M:%S");
		return oss.str();
	}

   public:
	enum Level {
		DEBUG,
		INFO,
		WARN,
		ERR
	};

	Logger(const std::string& filename) {
		logFile.open(filename);
		if (!logFile.is_open()) {
			// throw std::runtime_error("Could not open log file: " + filename);
		}
	}

	~Logger() {
		if (logFile.is_open()) {
			logFile.close();
		}
	}
	template <typename... T>
	void log(Level level, T&&... message) {
		if (!logFile.is_open()) return;

		std::string levelStr;
		switch (level) {
			case DEBUG:
				levelStr = "DEBUG";
			case INFO:
				levelStr = "INFO";
				break;
			case WARN:
				levelStr = "WARNING";
				break;
			case ERR:
				levelStr = "ERROR";
				break;
		}

		logFile << "[" << currentTimestamp() << "] "
				<< std::setw(7) << std::left << levelStr << " : ";
		(logFile << ... << message) << std::endl;
	}
};