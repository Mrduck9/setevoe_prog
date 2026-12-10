// Сервер системы заявок: принимает заявку, десериализует её,
// выводит в консоль и дополнительно пишет в файл tickets.txt.

#include <tcp_socket.hpp>
#include <ticket.hpp>

#include <iostream>
#include <fstream>

int main()
{
    Startup();

    const std::string address = "127.0.0.1";
    const short port = 12345;

    try
    {
        TcpServer server;
        server.Listen(address, port);

        std::cout << "Server started on " << address << ":" << port << std::endl;
        std::cout << "Waiting for a client to submit a ticket..." << std::endl;

        TcpSocket client = server.Accept();
        std::cout << "Client connected. Waiting for data..." << std::endl;

        // Получаем данные от клиента (одна заявка = одна строка)
        const std::string received_data = client.ReceiveLine();
        if (received_data.empty())
        {
            std::cerr << "Client disconnected without sending data." << std::endl;
            Cleanup();
            return 1;
        }

        // Десериализация
        const SupportTicket ticket = SupportTicket::Deserialize(received_data);

        // Вывод в консоль
        std::cout << "\nNew Ticket Received:" << std::endl;
        ticket.Print();

        // Дополнительно: вывод в файл
        std::ofstream out_file("tickets.txt", std::ios::app);
        if (out_file.is_open())
        {
            out_file << "Name: " << ticket.name
                     << " | Priority: " << ticket.priority
                     << " | Time: " << ticket.resolution_time
                     << " | Desc: " << ticket.description << std::endl;
            out_file.close();
            std::cout << "Ticket saved to tickets.txt" << std::endl;
        }
        else
        {
            std::cerr << "Failed to open file for writing." << std::endl;
        }

        // Отправляем подтверждение
        client.Send("Ticket received successfully!\n");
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
