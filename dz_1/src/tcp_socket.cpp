#include <tcp_socket.hpp>

#include <stdexcept>

namespace
{
    // Общая проверка адреса: и клиент, и сервер должны её делать,
    // иначе ошибка в адресе проявится как «загадочный» отказ connect/bind
    void ResolveAddress(const std::string& address, short port, sockaddr_in& addr)
    {
        addr = sockaddr_in{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(static_cast<unsigned short>(port));

        // inet_pton возвращает 1 при успехе, 0 — если строка не является IPv4-адресом
        if (inet_pton(AF_INET, address.c_str(), &addr.sin_addr) != 1)
        {
            throw std::runtime_error("Invalid IP address: " + address);
        }
    }
}

TcpSocket::TcpSocket(TcpSocket&& other) noexcept
    : sock_(other.sock_), buffer_(std::move(other.buffer_))
{
    other.sock_ = INVALID_SOCKET;
}

TcpSocket& TcpSocket::operator=(TcpSocket&& other) noexcept
{
    if (this != &other)
    {
        Close();
        sock_ = other.sock_;
        buffer_ = std::move(other.buffer_);
        other.sock_ = INVALID_SOCKET;
    }
    return *this;
}

TcpSocket::~TcpSocket()
{
    Close();
}

void TcpSocket::Close()
{
    if (sock_ != INVALID_SOCKET)
    {
        close(sock_);
        sock_ = INVALID_SOCKET;
    }
    buffer_.clear();
}

void TcpSocket::Send(const std::string& data)
{
    if (sock_ == INVALID_SOCKET) return;

    // send может отправить меньше, чем попросили — досылаем в цикле
    size_t total_sent = 0;
    while (total_sent < data.size())
    {
        ssize_t sent = send(sock_,
                            data.c_str() + total_sent,
                            static_cast<netsize_t>(data.size() - total_sent),
                            0);
        if (sent <= 0) break;
        total_sent += static_cast<size_t>(sent);
    }
}

void TcpSocket::Send(const std::vector<char>& data)
{
    if (sock_ == INVALID_SOCKET) return;

    size_t total_sent = 0;
    while (total_sent < data.size())
    {
        ssize_t sent = send(sock_,
                            data.data() + total_sent,
                            static_cast<netsize_t>(data.size() - total_sent),
                            0);
        if (sent <= 0) break;
        total_sent += static_cast<size_t>(sent);
    }
}

bool TcpSocket::FillBuffer()
{
    if (sock_ == INVALID_SOCKET) return false;

    char chunk[4096];
    ssize_t bytes = recv(sock_, chunk, static_cast<netsize_t>(sizeof(chunk)), 0);
    if (bytes <= 0) return false; // соединение закрыто или ошибка

    buffer_.append(chunk, static_cast<size_t>(bytes));
    return true;
}

std::string TcpSocket::ReceiveLine()
{
    while (true)
    {
        const size_t pos = buffer_.find('\n');
        if (pos != std::string::npos)
        {
            std::string line = buffer_.substr(0, pos);
            buffer_.erase(0, pos + 1);
            // отрезаем '\r', если строка пришла в CRLF-формате
            if (!line.empty() && line.back() == '\r') line.pop_back();
            return line;
        }

        if (!FillBuffer()) return {}; // соединение закрыто
    }
}

std::string TcpSocket::ReceiveUntil(const std::string& delimiter)
{
    while (true)
    {
        const size_t pos = buffer_.find(delimiter);
        if (pos != std::string::npos)
        {
            const size_t end = pos + delimiter.size();
            std::string part = buffer_.substr(0, end);
            buffer_.erase(0, end);
            return part;
        }

        if (!FillBuffer())
        {
            // соединение закрылось, не прислав разделитель — отдаём что есть
            std::string part;
            part.swap(buffer_);
            return part;
        }
    }
}

std::string TcpSocket::Receive()
{
    if (buffer_.empty() && !FillBuffer()) return {};

    std::string part;
    part.swap(buffer_);
    return part;
}

void TcpClient::Connect(const std::string& address, short port)
{
    sockaddr_in addr{};
    ResolveAddress(address, port, addr);

    sock_ = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_ == INVALID_SOCKET)
    {
        throw std::runtime_error("Error creating socket");
    }

    if (connect(sock_, reinterpret_cast<sockaddr*>(&addr), sizeof(sockaddr_in)) == -1)
    {
        Close();
        throw std::runtime_error("Error connecting to server");
    }
}

void TcpServer::Listen(const std::string& address, short port)
{
    sockaddr_in addr{};
    ResolveAddress(address, port, addr);

    sock_ = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_ == INVALID_SOCKET)
    {
        throw std::runtime_error("Error creating socket");
    }

    // Позволяет перезапустить сервер без ошибки "Address already in use"
    int opt = 1;
    setsockopt(sock_, SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char*>(&opt), sizeof(opt));

    if (bind(sock_, reinterpret_cast<sockaddr*>(&addr), sizeof(sockaddr_in)) == -1)
    {
        Close();
        throw std::runtime_error("Error binding socket");
    }

    if (listen(sock_, 5) == -1)
    {
        Close();
        throw std::runtime_error("Error listening socket");
    }
}

TcpSocket TcpServer::Accept()
{
    socket_t client_sock = accept(sock_, nullptr, nullptr);
    if (client_sock == INVALID_SOCKET)
    {
        throw std::runtime_error("Error accepting client");
    }

    TcpSocket client;
    client.SetSocket(client_sock);
    return client;
}
