
#include <gtest/gtest.h>

#include <cpp_socket_lib/socket/udp_socket.h>
#include <cpp_socket_lib/socket/tcp_server_socket.h>
#include <cpp_socket_lib/socket/ipc/ipc_server_socket.h>
#include <cpp_socket_lib/socket/ipc/datagram_ipc_socket.h>

namespace kt
{
    /**
     * Ensure that we can bind to the same port using TCP and UDP sockets.
     * 
     * In this case, when UDP binds first.
     */
    TEST(ScenarioTest, UDPThenTCPBindSamePort)
    {
        kt::UDPSocket socket;
        std::expected<kt::SocketAddress, int> bindResult = socket.bind(kt::InternetProtocolVersion::IPV4);
        ASSERT_TRUE(bindResult);
        ASSERT_NE(std::nullopt, socket.getListeningPort());

        kt::TCPServerSocket server(std::nullopt, socket.getListeningPort().value(), 20, kt::InternetProtocolVersion::IPV4);

        ASSERT_EQ(server.getPort(), socket.getListeningPort().value());

        server.close();
        socket.close();
    }

    /**
     * Ensure that we can bind to the same port using TCP and UDP sockets.
     * 
     * In this case, when TCP binds first.
     */
    TEST(ScenarioTest, TCPThenUDPBindSamePort)
    {
        kt::TCPServerSocket server;

        kt::UDPSocket socket;
        std::expected<kt::SocketAddress, int> bindResult = socket.bind(kt::InternetProtocolVersion::Any, std::nullopt, server.getPort());
        ASSERT_TRUE(bindResult);
        ASSERT_NE(std::nullopt, socket.getListeningPort());

        ASSERT_EQ(server.getPort(), socket.getListeningPort().value());

        server.close();
        socket.close();
    }

    /**
     * Ensure that we can bind two UDP sockets to the same address by setting SO_REUSEADDR in the pre-bind handler.
     */
    TEST(ScenarioTest, TwoUDPSocketsBindingToSamePort)
    {
        std::function<void(SOCKET&)> setReuseAddrOption = [](SOCKET& s) {
            constexpr int enableOption = 1;
            ASSERT_EQ(0, setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&enableOption), sizeof(enableOption)));
#ifdef __APPLE__
            // SO_REUSEPORT is not available in Windows and only required for MacOS
            ASSERT_EQ(0, setsockopt(s, SOL_SOCKET, SO_REUSEPORT, reinterpret_cast<const char*>(&enableOption), sizeof(enableOption)));
#endif
        };

        kt::UDPSocket socket;
        std::expected<kt::SocketAddress, int> bindResult = socket.bind(kt::InternetProtocolVersion::Any, std::nullopt, 0, setReuseAddrOption);
        ASSERT_TRUE(bindResult);

        ASSERT_TRUE(socket.getListeningPort().has_value());
        kt::UDPSocket socket2;
        bindResult = socket2.bind(kt::InternetProtocolVersion::Any, std::nullopt, socket.getListeningPort().value(), setReuseAddrOption);
        ASSERT_TRUE(bindResult);
        ASSERT_TRUE(socket2.getListeningPort().has_value());
        
        ASSERT_EQ(socket.getListeningPort().value(), socket2.getListeningPort().value());

        kt::UDPSocket sendSocket;
        const std::string data = "TwoUDPSocketsBindingToSamePort";
        std::pair<int, kt::SocketAddress> sendResult = sendSocket.sendTo("localhost", socket.getListeningPort().value(), data);
        ASSERT_NE(0, sendResult.first);

        // Make sure only one of the sockets is ready to read, not both
        while(!socket.ready() && !socket2.ready()) {}
        ASSERT_TRUE(socket2.ready() || socket.ready());

        socket.close();
        socket2.close();

        sendSocket.close();
    }

    // The tcp README example
    TEST(ScenarioTest, TcpExampleTest)
    {
        // Create a new TCP ServerSocket
        kt::TCPServerSocket server(std::nullopt, 56756, 20, kt::InternetProtocolVersion::IPV6);

        // Create new TCP socket
        kt::TCPSocket client("::1", server.getPort());

        // Accept the incoming connection at the server
        kt::TCPSocket serverSocket = server.accept();

        // Send string with text before and after the delimiter
        const std::string testString = "TCP Delimiter Test";
        const char delimiter = '~';
        if (client.send(testString + delimiter + "other string") == 0)
        {
            std::cout << "Failed to send test string" << std::endl;
            return;
        }

        if (serverSocket.ready())
        {
            std::string response = serverSocket.receiveToDelimiter(delimiter);
            // Check that the received string is the same as the string sent by the client
            ASSERT_EQ(response, testString);
        }

        // Close all sockets
        client.close();
        server.close();
        serverSocket.close();
    }

    // The udp README example
    TEST(ScenarioTest, UdpExampleTest)
    {
        // The socket receiving data must first be bound
        kt::UDPSocket socket;
        socket.bind(kt::InternetProtocolVersion::IPV4, std::nullopt, 37893);

        kt::UDPSocket client;
        const std::string testString = "UDP test string";
        if (client.sendTo("localhost", 37893, testString).first == 0)
        {
            std::cout << "Failed to send to address." << std::endl;
            return;
        }

        if (socket.ready())
        {
            std::expected<std::pair<std::string, kt::SocketAddress>, int> recieved = socket.receiveFrom(testString.size());
            ASSERT_TRUE(recieved);
            ASSERT_EQ(testString, recieved.value().first);
        }

        socket.close();
    }

    // The stream ipc README example
    TEST(ScenarioTest, StreamIpcExampleTest)
    {
        const std::string ipcChannel = "/tmp/ipcExample.sock";
        // Create a new StreamIPCSocket
        kt::IPCServerSocket server(ipcChannel);

        // Create new IPC socket
        kt::StreamIPCSocket client(ipcChannel);

        // Accept the incoming connection at the server
        kt::StreamIPCSocket serverSocket = server.accept();

        // Send string with text before and after the delimiter
        const std::string testString = "IPC Delimiter Test";
        if (client.send(testString) == 0)
        {
            std::cout << "Failed to send test string" << std::endl;
            return;
        }

        if (serverSocket.ready())
        {
            std::string response = serverSocket.receiveAll();
            // Check that the received string is the same as the string sent by the client
            ASSERT_EQ(response, testString);
        }

        // Close all sockets
        client.close();
        server.close();
        serverSocket.close();
    }

#ifndef _WIN32
    // The datagram ipc README example
    TEST(ScenarioTest, DatagramIpcExampleTest)
    {
        const std::string socketPath = "/tmp/my-socket.sock";

        // The socket receiving data must first be bound
        kt::DatagramIPCSocket socket;
        socket.bind(socketPath);

        kt::DatagramIPCSocket client;
        const std::string testString = "UDP test string";
        if (client.sendTo(socketPath, testString) == 0)
        {
            std::cout << "Failed to send." << std::endl;
            return;
        }

        if (socket.ready())
        {
            std::expected<std::pair<std::string, std::string>, int> recieved = socket.receiveFrom(testString.size());
            ASSERT_TRUE(recieved);
            ASSERT_EQ(testString, recieved.value().first);
        }

        socket.close();
    }
#endif
}
