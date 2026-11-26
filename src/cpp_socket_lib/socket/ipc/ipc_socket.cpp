#include <cpp_socket_lib/socket/ipc/ipc_socket.h>

namespace kt
{
    int IPCSocket::removeSocketPath(const std::string &socketPath)
    {
        return std::remove(socketPath.c_str());
    }
}
