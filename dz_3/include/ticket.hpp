#pragma once

// Заявка в техподдержку: данные + сериализация в строку и обратно.
// Формат строки: Имя|Описание|Приоритет|Время
// Разделитель '|' внутри полей заменяется на '¦', чтобы не сломать формат.

#include <string>
#include <sstream>
#include <iostream>

struct SupportTicket
{
    std::string name;
    std::string description;
    int priority = 0;
    double resolution_time = 0.0;

    // Сериализация в строку формата: "Имя|Описание|Приоритет|Время"
    std::string Serialize() const
    {
        std::stringstream ss;
        ss << Escape(name) << "|"
           << Escape(description) << "|"
           << priority << "|"
           << resolution_time;
        return ss.str();
    }

    // Десериализация из строки
    static SupportTicket Deserialize(const std::string& data)
    {
        SupportTicket ticket;

        std::stringstream ss(data);
        std::string name, desc, prio_str, time_str;
        std::getline(ss, name, '|');
        std::getline(ss, desc, '|');
        std::getline(ss, prio_str, '|');
        std::getline(ss, time_str, '|');

        ticket.name = Unescape(name);
        ticket.description = Unescape(desc);

        // Если данные битые — ставим значения по умолчанию
        try { ticket.priority = std::stoi(prio_str); }
        catch (...) { ticket.priority = 0; }

        try { ticket.resolution_time = std::stod(time_str); }
        catch (...) { ticket.resolution_time = 0.0; }

        return ticket;
    }

    void Print() const
    {
        std::cout << "--- Support Ticket ---\n"
                  << "Name: " << name << "\n"
                  << "Description: " << description << "\n"
                  << "Priority: " << priority << "\n"
                  << "Resolution Time: " << resolution_time << " hours\n"
                  << "----------------------" << std::endl;
    }

private:
    // '|' и переводы строк ломают формат — заменяем их на безопасные символы
    static std::string Escape(const std::string& text)
    {
        std::string result = text;
        for (char& c : result)
        {
            if (c == '|') c = '\xA6';  // ¦
            if (c == '\n' || c == '\r') c = ' ';
        }
        return result;
    }

    static std::string Unescape(const std::string& text)
    {
        std::string result = text;
        for (char& c : result)
        {
            if (c == '\xA6') c = '|';
        }
        return result;
    }
};
