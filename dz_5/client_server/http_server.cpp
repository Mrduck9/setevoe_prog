// HTTP-сервер с отображением текстовых файлов (.txt / .log).
//
// Корень раздачи — директория, из которой запущен сервер (рабочий каталог).
// Пример: сервер запущен в /home/user/projects/network, клиент запросил
// http://127.0.0.1:8080/homework/file.txt — отдаётся
// /home/user/projects/network/homework/file.txt.
//
// Если файла нет (или запрос пытается выйти за пределы корня) — 404 NOT FOUND.

#include <tcp_socket.hpp>

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <filesystem>

namespace fs = std::filesystem;

namespace
{
    // Формирует и отправляет полный HTTP-ответ
    void SendResponse(TcpSocket& client,
                      const std::string& status,
                      const std::string& contentType,
                      const std::string& body)
    {
        std::ostringstream response;
        response << "HTTP/1.1 " << status << "\r\n";
        response << "Content-Type: " << contentType << "\r\n";
        response << "Content-Length: " << body.size() << "\r\n";
        response << "Connection: close\r\n";
        response << "\r\n";
        response << body;

        client.Send(response.str());
    }

    // Разбирает первую строку запроса: "GET /path HTTP/1.1"
    // Возвращает false, если строка не похожа на HTTP-запрос
    bool ParseRequestLine(const std::string& line,
                          std::string& method,
                          std::string& url,
                          std::string& version)
    {
        std::istringstream iss(line);
        return static_cast<bool>(iss >> method >> url >> version);
    }

    // URL приходит в процентном кодировании — раскодируем %XX
    std::string UrlDecode(const std::string& text)
    {
        std::string result;
        result.reserve(text.size());

        for (size_t i = 0; i < text.size(); ++i)
        {
            if (text[i] == '%' && i + 2 < text.size())
            {
                const std::string hex = text.substr(i + 1, 2);
                try
                {
                    result.push_back(static_cast<char>(std::stoi(hex, nullptr, 16)));
                    i += 2;
                    continue;
                }
                catch (const std::exception&)
                {
                    // не корректный %XX — оставляем символ как есть
                }
            }

            // '+' в URL означает пробел
            if (text[i] == '+')
            {
                result.push_back(' ');
                continue;
            }

            result.push_back(text[i]);
        }

        return result;
    }
}

int main()
{
    Startup();

    const std::string address = "127.0.0.1";
    const short port = 8080;

    // Корень раздачи — текущая рабочая директория (то есть каталог, из которого
    // запущен сервер). При запуске из Visual Studio Code через F5 cwd = корень
    // проекта, поэтому файлы кладём рядом с bin/, например site/index.txt.
    const fs::path root = fs::current_path();

    try
    {
        TcpServer server;
        server.Listen(address, port);

        std::cout << "HTTP Server started on http://" << address << ":" << port << "/" << std::endl;
        std::cout << "Serving files from: " << root.string() << std::endl;
        std::cout << "Example: http://" << address << ":" << port << "/site/index.txt" << std::endl;
        std::cout << "Press Ctrl+C to stop." << std::endl;

        while (true)
        {
            TcpSocket client = server.Accept();

            // Читаем заголовки запроса до пустой строки
            const std::string request = client.ReceiveUntil("\r\n\r\n");
            if (request.empty()) continue;

            const std::string first_line = request.substr(0, request.find("\r\n"));
            std::cout << "Request: " << first_line << std::endl;

            std::string method, url, version;
            if (!ParseRequestLine(first_line, method, url, version))
            {
                SendResponse(client, "400 Bad Request", "text/plain; charset=utf-8",
                             "Malformed request.");
                continue;
            }

            if (method != "GET")
            {
                SendResponse(client, "405 Method Not Allowed", "text/plain; charset=utf-8",
                             "Only GET method is allowed.");
                continue;
            }

            // Отрезаем query string (?...) и ведущий '/'
            const size_t query = url.find('?');
            if (query != std::string::npos) url.erase(query);

            std::string relative = UrlDecode(url);
            while (!relative.empty() && relative.front() == '/') relative.erase(0, 1);

            // Пустой путь — подсказка, что запрашивать
            if (relative.empty())
            {
                SendResponse(client, "200 OK", "text/plain; charset=utf-8",
                             "HTTP server is running.\n"
                             "Request a .txt or .log file, for example: /site/index.txt\n");
                continue;
            }

            // Полный путь и его нормализация (защита от ../)
            const fs::path requested = root / relative;

            std::error_code ec;
            const fs::path canonical_path = fs::weakly_canonical(requested, ec);
            const fs::path canonical_root = fs::weakly_canonical(root, ec);

            const std::string path_str = canonical_path.generic_string();
            const std::string root_str = canonical_root.generic_string();

            // Файл должен лежать внутри корня раздачи
            const bool is_safe =
                path_str.compare(0, root_str.size(), root_str) == 0;

            const std::string extension = canonical_path.extension().string();
            const bool is_valid_ext = (extension == ".txt" || extension == ".log");

            if (is_safe && is_valid_ext &&
                fs::exists(canonical_path, ec) &&
                fs::is_regular_file(canonical_path, ec))
            {
                std::ifstream file(canonical_path, std::ios::binary);
                if (!file)
                {
                    SendResponse(client, "500 Internal Server Error", "text/plain; charset=utf-8",
                                 "Cannot open file.");
                    continue;
                }

                std::ostringstream content;
                content << file.rdbuf();

                SendResponse(client, "200 OK", "text/plain; charset=utf-8", content.str());
                std::cout << "File sent: " << relative << std::endl;
            }
            else
            {
                SendResponse(client, "404 NOT FOUND", "text/plain; charset=utf-8",
                             "Requested file not found: /" + relative + "\n");
                std::cout << "File not found: " << relative << std::endl;
            }

            // Клиент отключается сам: ответ уходит с Connection: close
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Server error: " << e.what() << std::endl;
        Cleanup();
        return 1;
    }

    Cleanup();
    return 0;
}
