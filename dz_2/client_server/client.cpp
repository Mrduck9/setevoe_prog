// Клиент игры «Камень — ножницы — бумага».
// Подключается к серверу, отправляет свой ход и ждёт состояние игрока.
//
// Протокол обмена (по одной строке в каждом сообщении):
//   сервер -> клиент : приглашение ввести ход
//   клиент -> сервер : ход (r / p / s)
//   сервер -> клиент : состояние игрока (выиграл / проиграл / ничья)

#include <tcp_socket.hpp>

#include <iostream>
#include <string>

int main()
{
    Startup();

    std::cout << "Enter IP-address [xxx.xxx.xxx.xxx:ppppp]:" << std::endl;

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
        std::cerr << "Error: wrong IP address format" << std::endl;
        Cleanup();
        return 1;
    }

    try
    {
        TcpClient client;
        client.Connect(address, port);

        std::cout << "Connected to server. Waiting for game to start..." << std::endl;

        // 1. Приглашение ввести ход
        std::cout << client.ReceiveLine() << std::flush;

        // 2. Отправляем свой ход
        std::string move;
        std::getline(std::cin, move);
        client.Send(move + "\n");

        // 3. Ждём результат
        std::string result = client.ReceiveLine();
        std::cout << "Result: " << result << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        Cleanup();
        return 1;
    }

    Cleanup();
    return 0;
}
