// Клиент системы заявок: спрашивает данные у пользователя,
// сериализует заявку и отправляет её на сервер.

#include <tcp_socket.hpp>
#include <ticket.hpp>

#include <iostream>
#include <string>

int main()
{
    Startup();

    std::cout << "Enter IP-address [127.0.0.1:12345]:" << std::endl;

    std::string line;
    std::getline(std::cin, line);

    // Простой разбор адреса: если двоеточия нет — остаются значения по умолчанию
    std::string address = "127.0.0.1";
    short port = 12345;
    try
    {
        const size_t colon = line.find(':');
        if (colon != std::string::npos)
        {
            address = line.substr(0, colon);
            port = static_cast<short>(std::stoi(line.substr(colon + 1)));
        }
    }
    catch (const std::exception&)
    {
        std::cerr << "Error: wrong IP address format" << std::endl;
        Cleanup();
        return 1;
    }

    try
    {
        TcpClient client;
        client.Connect(address, port);

        SupportTicket ticket;

        std::cout << "\n--- Create Support Ticket ---\n";

        std::cout << "Enter your name: ";
        std::getline(std::cin, ticket.name);

        std::cout << "Describe the problem: ";
        std::getline(std::cin, ticket.description);

        std::cout << "Enter priority (1-5): ";
        std::string prio_str;
        std::getline(std::cin, prio_str);
        try { ticket.priority = std::stoi(prio_str); }
        catch (...) { ticket.priority = 1; }

        std::cout << "Enter resolution time (in hours): ";
        std::string time_str;
        std::getline(std::cin, time_str);
        try { ticket.resolution_time = std::stod(time_str); }
        catch (...) { ticket.resolution_time = 0.0; }

        // Сериализация и отправка (с переводом строки — границей сообщения)
        const std::string payload = ticket.Serialize();
        client.Send(payload + "\n");

        std::cout << "Ticket sent to server." << std::endl;

        // Ожидаем подтверждения
        const std::string response = client.ReceiveLine();
        std::cout << "Server response: " << response << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Client error: " << e.what() << std::endl;
        Cleanup();
        return 1;
    }

    Cleanup();
    return 0;
}
