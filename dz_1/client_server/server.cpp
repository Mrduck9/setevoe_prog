// Сервер: принимает одно подключение и печатает всё, что присылает клиент.

#include <tcp_socket.hpp>

#include <iostream>

int main()
{
    Startup();

    const std::string address = "127.0.0.1";
    const short port = 12345;

    try
    {
        TcpServer server;
        server.Listen(address, port);

        std::cout << "Started listening connections on " << address << ":" << port << std::endl;

        TcpSocket client = server.Accept();
        std::cout << "Client connected." << std::endl;

        // Читаем построчно: так каждое сообщение клиента печатается отдельно
        while (true)
        {
            std::string data = client.ReceiveLine();
            if (data.empty()) break;
            std::cout << data << std::endl;
        }

        std::cout << "Client disconnected." << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        Cleanup();
        return 1;
    }

    Cleanup();
    return 0;
}
