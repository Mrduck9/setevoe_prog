// Сервер игры «Камень — ножницы — бумага».
// Ждёт два последовательных подключения, получает ход от каждого игрока,
// определяет победителя и отправляет обоим их состояние.
//
// Протокол обмена (по одной строке в каждом сообщении):
//   сервер -> клиент : приглашение ввести ход
//   клиент -> сервер : ход (r / p / s)
//   сервер -> клиент : состояние игрока (выиграл / проиграл / ничья)

#include <tcp_socket.hpp>
#include <game_rules.hpp>

#include <iostream>
#include <string>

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

        std::cout << "Waiting for player 1..." << std::endl;
        TcpSocket player1 = server.Accept();
        std::cout << "Player 1 connected." << std::endl;

        std::cout << "Waiting for player 2..." << std::endl;
        TcpSocket player2 = server.Accept();
        std::cout << "Player 2 connected. Starting game!" << std::endl;

        // Обоим игрокам — одинаковое приглашение: протокол симметричный,
        // клиенту достаточно прочитать ровно одну строку
        const std::string prompt = "Enter your move (r - rock, p - paper, s - scissors): ";
        player1.Send(prompt + "\n");
        player2.Send(prompt + "\n");

        const std::string move1_text = player1.ReceiveLine();
        const std::string move2_text = player2.ReceiveLine();

        if (move1_text.empty() || move2_text.empty())
        {
            std::cerr << "One of the players disconnected." << std::endl;
            Cleanup();
            return 1;
        }

        Move move1{}, move2{};
        if (!ParseMove(move1_text, move1) || !ParseMove(move2_text, move2))
        {
            const std::string error = "Error: invalid move. You must enter r, p or s.\n";
            player1.Send(error);
            player2.Send(error);
            std::cerr << "Invalid move received." << std::endl;
            Cleanup();
            return 1;
        }

        std::cout << "Player 1 chose: " << MoveName(move1) << std::endl;
        std::cout << "Player 2 chose: " << MoveName(move2) << std::endl;

        const Outcome outcome = Judge(move1, move2);

        // Каждому игроку — его собственное состояние
        std::string msg1, msg2;
        if (outcome == Outcome::Draw)
        {
            msg1 = OutcomeText(Outcome::Draw);
            msg2 = OutcomeText(Outcome::Draw);
        }
        else if (outcome == Outcome::FirstWins)
        {
            msg1 = OutcomeText(Outcome::FirstWins);
            msg2 = OutcomeText(Outcome::SecondWins);
        }
        else
        {
            msg1 = OutcomeText(Outcome::SecondWins);
            msg2 = OutcomeText(Outcome::FirstWins);
        }

        // Дописываем, кто что показал — так результат понятнее
        msg1 += std::string(" (you: ") + MoveName(move1) + ", opponent: " + MoveName(move2) + ")";
        msg2 += std::string(" (you: ") + MoveName(move2) + ", opponent: " + MoveName(move1) + ")";

        player1.Send(msg1 + "\n");
        player2.Send(msg2 + "\n");

        std::cout << "Game finished. Results sent." << std::endl;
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
