/*
 * Простой вариант клиента.
 * Подключение через сокеты.
 * Передаёт текст на сервер.
 * Закрытие подключения.
 */
#include <string>
#include <iostream>
#include <sstream>
#include <winsock2.h>
#include <Ws2tcpip.h>

const int SERVER_PORT = 8080;
const std::string HOST_NAME = "127.0.0.1";

int main() {
    // Start WSAData
    WSADATA WSAData;
    WSAStartup(MAKEWORD(2, 2), &WSAData);
    // Set up the socket
    SOCKADDR_IN addr;
    SOCKET server = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    inet_pton(AF_INET, HOST_NAME.c_str(), &addr.sin_addr.s_addr);
    addr.sin_family = AF_INET;
    addr.sin_port = htons(SERVER_PORT);

    // Connect to the server
    const int connect_result = connect(server, (SOCKADDR *)&addr, sizeof(addr));
    if (connect_result == SOCKET_ERROR) {
        throw std::runtime_error("Error connecting to server!");
    }
    std::cout << "Connected to server!" << std::endl;

    // Send the message
    // The +1 to the size here is just to include null terminated character,
    // so that the message is printable by the client
    std::string message;
    std::cout << "Enter message: ";
    std::cin >> message;
    const int send_result = send(server, message.c_str(), message.size() + 1, 0);
    if (send_result == SOCKET_ERROR) {
        DWORD error_code = GetLastError();
        std::stringstream ss;
        ss << "Error sending message to server: " << error_code;
        throw std::runtime_error(ss.str());
    }
    std::cout << "Message sent (" << message.size() + 1 << "b)" << std::endl;

    // Close the server socket and cleanup WSA after we have sent the message
    closesocket(server);
    WSACleanup();
    return 0;
}