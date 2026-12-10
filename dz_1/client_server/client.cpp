// Клиент: подключается к серверу и отправляет введённые строки.
// Выход — команда .exit или Ctrl+Z (Windows) / Ctrl+D (Linux).

#include <tcp_socket.hpp>

#include <iostream>
#include <string>

int main()
{
    Startup();

    std::cout << "Enter IP-address to connect to [xxx.xxx.xxx.xxx:ppppp]:" << std::endl;

    std::string line;
    std::getline(std::cin, line);

    std::string address;
    short port = 0;
    try
    {
        size_t colon = line.find(':');
        if (colon == std::string::npos) throw std::exception{};
        address = line.substr(0, colon);
        port = static_cast<short>(std::stoi(line.substr(colon + 1)));
    }
    catch (const std::exception&)
    {
        std::cerr << "Error occured: wrong IP address format" << std::endl;
        Cleanup();
        return 1;
    }

    try
    {
        TcpClient client;
        client.Connect(address, port);

        std::cout << "Connected, start writing messages!" << std::endl;

        while (true)
        {
            if (!std::getline(std::cin, line)) break; // EOF
            if (line == ".exit") break;
            // TCP — поток байт: добавляем перевод строки, чтобы сервер видел
            // границы сообщений и не склеивал два подряд идущих
            client.Send(line + "\n");
        }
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
