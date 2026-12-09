#pragma once
#include <fstream>
#include <string>
#include <sstream>

struct SaveData {
	int highScore = 0;
	int lastScore = 0;
	int highestLevel = 1;
};

class SaveManager {
public:
	static void Save(const SaveData& data, const std::string& filePath = "save_data.json") {
		std::ofstream out(filePath);
		if (!out.is_open()) return;

		out << "{\n"
			<< " \"highScore\": " << data.highScore << ",\n"
			<< " \"lastScore\": " << data.lastScore << ",\n"
			<< " \"highestLevel\": " << data.highestLevel << ",\n"
			<< "}\n";
	}

	static SaveData Load(const std::string& filePath = "save_data.json") {
		SaveData data;
		std::ifstream in(filePath);
		if (!in.is_open()) return data;

		std::stringstream buffer;
		buffer << in.rdbuf();
		std::string content = buffer.str();

		data.highScore = ExtractInt(content, "\"highScore\"", 0);
		data.lastScore = ExtractInt(content, "\"lastScore\"", 0);
		data.highestLevel = ExtractInt(content, "\"highestLevel\"", 1);
		return data;
	}

private:
	static int ExtractInt(const std::string& json, const std::string& key, int fallback) {
		size_t keyPos = json.find(key);
		if (keyPos == std::string::npos) return fallback;

		size_t colonPos = json.find(':', keyPos + key.length());
		if (colonPos == std::string::npos) return fallback;

		try {
			return std::stoi(json.substr(colonPos + 1));
		}
		catch (...) {
			return fallback;
		}
	}
};