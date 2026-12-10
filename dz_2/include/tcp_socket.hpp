#pragma once

// Базовый класс, инкапсулирующий работу с сокетом Беркли по принципу RAII:
// время жизни сокета привязано к времени жизни объекта.
// Наружу не выходят ни дескрипторы, ни C-строки, ни указатели.

#include <network_common.hpp>

#include <string>
#include <vector>

class TcpSocket
{
    // TcpServer::Accept должен «надеть» уже принятый дескриптор на объект
    friend class TcpServer;

public:
    TcpSocket() = default;

    // Копирование запрещено: иначе дескриптор будет закрыт дважды
    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    // Перемещение разрешено
    TcpSocket(TcpSocket&& other) noexcept;
    TcpSocket& operator=(TcpSocket&& other) noexcept;

    // Деструктор гарантирует закрытие сокета
    virtual ~TcpSocket();

    void Close();

    // Отправка данных: строка и «сырой» буфер
    void Send(const std::string& data);
    void Send(const std::vector<char>& data);

    // Чтение одной строки, завершённой '\n' (сам '\n' в результат не входит).
    // Пустая строка = соединение закрыто.
    // Именно построчное чтение избавляет от проблемы «склеивания» сообщений:
    // TCP — это поток байт, и два вызова send могут прийти одним recv.
    std::string ReceiveLine();

    // Чтение до указанной последовательности включительно (нужно для HTTP).
    std::string ReceiveUntil(const std::string& delimiter);

    // «Сырое» чтение очередного куска данных (то, что уже пришло)
    std::string Receive();

protected:
    // Нужен классу TcpServer::Accept, наружу не торчит
    void SetSocket(socket_t s) { sock_ = s; }

    // Дочитывает данные из сокета во внутренний буфер. false = соединение закрыто.
    bool FillBuffer();

    socket_t sock_ = INVALID_SOCKET;
    std::string buffer_; // ещё не выданные принятые байты
};

// Клиент: наружу выставлены только нужные методы (protected-наследование + using)
class TcpClient : protected TcpSocket
{
public:
    using TcpSocket::Close;
    using TcpSocket::Receive;
    using TcpSocket::ReceiveLine;
    using TcpSocket::ReceiveUntil;
    using TcpSocket::Send;

    TcpClient() = default;

    void Connect(const std::string& address, short port);
};

// Сервер: наружу выставлены только Listen/Accept/Send/Close
class TcpServer : protected TcpSocket
{
public:
    using TcpSocket::Close;
    using TcpSocket::Send;

    TcpServer() = default;

    void Listen(const std::string& address, short port);
    TcpSocket Accept();
};
