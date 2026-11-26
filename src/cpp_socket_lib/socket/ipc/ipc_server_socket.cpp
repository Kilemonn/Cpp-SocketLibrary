#include <cpp_socket_lib/socket/ipc/ipc_server_socket.h>
#include <cpp_socket_lib/socket_exceptions/socket_error.h>
#include <cpp_socket_lib/socket_exceptions/socket_exception.hpp>
#include <cpp_socket_lib/socket_exceptions/binding_exception.hpp>
#include <cpp_socket_lib/socket_exceptions/timeout_exception.hpp>

#include <cstring> // for strncpy()

namespace kt
{
    IPCServerSocket::IPCServerSocket(const std::string &socketPath, const bool& override, const unsigned int& connectionBacklogSize, const std::optional<std::function<void(SOCKET &)>> &preBindSocketOperation) : socketPath(socketPath)
    {
        constructSocket(override, connectionBacklogSize, preBindSocketOperation);
    }

    IPCServerSocket::IPCServerSocket(const IPCServerSocket &socket)
    {
        this->socket = socket.socket;
        this->socketPath = socket.socketPath;
    }

    IPCServerSocket &IPCServerSocket::operator=(const IPCServerSocket &socket)
    {
        this->socket = socket.socket;
        this->socketPath = socket.socketPath;

        return *this;
    }

    SOCKET IPCServerSocket::getSocket() const
    {
        return socket;
    }

    std::string IPCServerSocket::getSocketPath() const
    {
        return socketPath;
    }

    void IPCServerSocket::constructSocket(const bool& override, const unsigned int& connectionBacklogSize, const std::optional<std::function<void(SOCKET &)>> &preBindSocketOperation)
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

        // When override is true, attempt to remove any existing socket path file before attempting to bind/create it
        if (override)
        {
            IPCSocket::removeSocketPath(socketPath);
        }

        socket = ::socket(AF_UNIX, SOCK_STREAM, 0);
        if (isInvalidSocket(this->socket))
        {
            throw kt::SocketException("Error creating IPC server socket: " + getErrorCode());
        }

        if (preBindSocketOperation.has_value())
        {
            preBindSocketOperation.value()(this->socket);
        }

        socklen_t socketSize = sizeof(addr);
        if (bind(this->socket, reinterpret_cast<sockaddr*>(&addr), socketSize) == -1)
        {
            this->close();
            throw kt::BindingException("Error binding to socket path [" + socketPath + "]. " + getErrorCode());
        }

        if (listen(this->socket, connectionBacklogSize) == -1)
        {
            this->close();
            throw kt::SocketException("Error listening on socket path " + socketPath + ": " + getErrorCode());
        }
    }

    StreamIPCSocket IPCServerSocket::accept(const long &timeout) const
    {
        if (timeout > 0)
        {
            int res = Socket::pollSocket(this->socket, timeout);
            if (res == -1)
            {
                throw kt::SocketException("Failed to poll as socket is no longer valid.");
            }
            else if (res == 0)
            {
                throw kt::TimeoutException("No applicable connections could be accepted during the time period specified " + std::to_string(timeout) + " microseconds.");
            }
        }

        sockaddr_un acceptedAddress{};
        socklen_t sockLen = sizeof(acceptedAddress);
        SOCKET temp = ::accept(this->socket, reinterpret_cast<sockaddr*>(&acceptedAddress), &sockLen);
        if (isInvalidSocket(temp))
        {
            throw kt::SocketException("Failed to accept connection. Socket is in an invalid state.");
        }

        return kt::StreamIPCSocket(temp, std::string(acceptedAddress.sun_path));
    }

    void IPCServerSocket::close()
    {
        Socket::close(socket);
        socket = kt::getInvalidSocketValue();
        IPCSocket::removeSocketPath(socketPath);
    }
}
