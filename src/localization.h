#pragma once
#include <string>
#include <map>
#include <vector>
#include <nlohmann/json.hpp> // Подключаем библиотеку

class Localization {
public:
    // Загрузить доступные языки из папки locales/
    void loadAvailableLanguages(const std::string& localesDir);

    // Установить текущий язык (например, "en" или "ru")
    bool setLanguage(const std::string& langCode);

    // Получить строку по ключу. Поддерживает вложенность через точку: "welcome.title"
    std::string t(const std::string& key) const;

    // Получить массив строк (например, для абзацев справки)
    std::vector<std::string> tArray(const std::string& key) const;

    // Получить список доступных языков (для выпадающего списка)
    std::vector<std::pair<std::string, std::string>> getAvailableLanguages() const;

private:
    nlohmann::json currentJson;
    std::string currentLangCode = "en";
    std::vector<std::pair<std::string, std::string>> availableLangs; // pair<code, native_name>

    // Вспомогательная функция для навигации по JSON по ключу с точкой
    const nlohmann::json* findValue(const nlohmann::json& j, const std::string& key) const;
};