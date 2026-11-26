#include <cpp_socket_lib/socket/ipc/stream_ipc_socket.h>
#include <cpp_socket_lib/socket/socket.h>
#include <cpp_socket_lib/socket_exceptions/socket_error.h>
#include <cpp_socket_lib/socket_exceptions/socket_exception.hpp>

#include <optional>

#include <cstring> // for strncpy()

namespace kt
{
    StreamIPCSocket::StreamIPCSocket(const std::string& socketPath, const std::optional<std::function<void(SOCKET&)>>& preConnectSocketOperation) : socketPath(socketPath) 
    {
        constructSocket(preConnectSocketOperation);
    }

    StreamIPCSocket::StreamIPCSocket(const SOCKET &socket, const std::string &socketPath) : socket(socket), socketPath(socketPath)
    {

    }

    StreamIPCSocket::StreamIPCSocket(const StreamIPCSocket &socket)
    {
        this->socket = socket.socket;
        this->socketPath = socket.socketPath;
    }

    StreamIPCSocket &StreamIPCSocket::operator=(const StreamIPCSocket &socket)
    {
        this->socket = socket.socket;
        this->socketPath = socket.socketPath;

        return *this;
    }

    SOCKET StreamIPCSocket::getSocket() const
    {
        return socket;
    }

    std::string StreamIPCSocket::getSocketPath() const
    {
        return socketPath;
    }

    void StreamIPCSocket::close()
    {
        Socket::close(socket);
        this->socket = getInvalidSocketValue();
    }

    void StreamIPCSocket::constructSocket(const std::optional<std::function<void(SOCKET&)>>& preConnectSocketOperation)
    {
#ifdef _WIN32
        WSADATA wsaData{};
        if (int res = WSAStartup(MAKEWORD(2, 2), &wsaData); res != 0)
        {
            throw kt::SocketException("WSAStartup Failed: " + std::to_string(res));
        }
#endif
        
        sockaddr_un addr{};
        addr.sun_family = AF_UNIX;

        if (socketPath.size() >= std::size(addr.sun_path))
        {
            socketPath.resize(std::size(addr.sun_path));
        }

#ifdef _WIN32
        strcpy_s(addr.sun_path, std::size(addr.sun_path), socketPath.c_str());
#else
        strncpy(addr.sun_path, socketPath.c_str(), std::size(addr.sun_path));
#endif

        socket = ::socket(AF_UNIX, SOCK_STREAM, 0);
        if (!isInvalidSocket(this->socket))
        {
            if (preConnectSocketOperation.has_value())
            {
                preConnectSocketOperation.value()(this->socket);
            }
            
            int connectionResult = connect(socket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
            if (connectionResult == 0)
            {
                return;
            }
        }

        throw kt::SocketException("Unable to connect to provided IPC path: [" + this->socketPath + "] " + getErrorCode());
    }
} // namespace kt
