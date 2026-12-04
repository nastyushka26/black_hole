#include "localization.h"
#include <fstream>
#include <filesystem>
#include <iostream>
#include <stdexcept>

const nlohmann::json* Localization::findValue(const nlohmann::json& j, const std::string& key) const {
    std::vector<std::string> parts;
    std::string current = "";
    for (char c : key) {
        if (c == '.') {
            parts.push_back(current);
            current = "";
        }
        else {
            current += c;
        }
    }
    parts.push_back(current);

    const nlohmann::json* currentJson = &j;
    for (const auto& part : parts) {
        if (currentJson->is_object()) {
            if (currentJson->contains(part)) {
                currentJson = &(*currentJson)[part];
            }
            else {
                return nullptr;
            }
        }
        else if (currentJson->is_array()) {
            try {
                size_t index = std::stoi(part);
                if (index < currentJson->size()) {
                    currentJson = &(*currentJson)[index];
                }
                else {
                    return nullptr;
                }
            }
            catch (...) {
                return nullptr; // Часть ключа не является числом
            }
        }
        else {
            return nullptr;
        }
    }
    return currentJson;
}

void Localization::loadAvailableLanguages(const std::string& localesDir) {
    availableLangs.clear();
    for (const auto& entry : std::filesystem::directory_iterator(localesDir)) {
        if (entry.path().extension() == ".json") {
            std::ifstream f(entry.path());
            if (f.is_open()) {
                try {
                    nlohmann::json j;
                    f >> j;
                    std::string code = j["_meta"]["code"];
                    std::string nativeName = j["_meta"]["native_name"];
                    availableLangs.push_back({ code, nativeName });
                }
                catch (...) {
                    std::cerr << "Failed to parse " << entry.path() << std::endl;
                }
            }
        }
    }
}

bool Localization::setLanguage(const std::string& langCode) {
    std::string path = "src/locales/" + langCode + ".json";
    std::ifstream f(path);
    if (!f.is_open()) return false;

    try {
        f >> currentJson;
        currentLangCode = langCode;
        return true;
    }
    catch (...) {
        return false;
    }
}

std::string Localization::t(const std::string& key) const {
    // Если ключа нет, возвращаем сам ключ (чтобы видеть пропуски)
    const nlohmann::json* val = findValue(currentJson, key);
    if (val && val->is_string()) {
        return val->get<std::string>();
    }
    return key;
}

std::vector<std::string> Localization::tArray(const std::string& key) const {
    std::vector<std::string> result;
    const nlohmann::json* val = findValue(currentJson, key);
    if (val && val->is_array()) {
        for (const auto& item : *val) {
            if (item.is_string()) result.push_back(item.get<std::string>());
        }
    }
    return result;
}

std::vector<std::pair<std::string, std::string>> Localization::getAvailableLanguages() const {
    return availableLangs;
}