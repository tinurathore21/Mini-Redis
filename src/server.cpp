
#include <iostream>
#include <unordered_map>
#include <string>
#include <sstream>
#include <algorithm>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

unordered_map<string, string> database;

string toUpper(string command)
{
    transform(command.begin(), command.end(),
              command.begin(), ::toupper);

    return command;
}

string processCommand(string input)
{
    stringstream ss(input);

    string command, key, value;

    ss >> command;

    if (command.empty())
        return "";

    command = toUpper(command);

    if (command == "SET")
    {
        if (!(ss >> key))
            return "Error: Key is missing.";

        getline(ss, value);

        size_t start = value.find_first_not_of(" \t");

        if (start == string::npos)
            return "Error: Value is missing.";

        value = value.substr(start);

        database[key] = value;

        return "OK";
    }

    else if (command == "GET")
    {
        if (!(ss >> key))
            return "Error: Key is missing.";

        auto it = database.find(key);

        if (it != database.end())
            return it->second;

        return "(nil)";
    }

    else if (command == "DEL")
    {
        if (!(ss >> key))
            return "Error: Key is missing.";

        return to_string(database.erase(key));
    }

    else
    {
        return "Error: Unknown command.";
    }
}

int main()
{
    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cout << "Winsock initialization failed!" << endl;
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(6379);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (bind(serverSocket, (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Bind failed: " << WSAGetLastError() << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR)
    {
        cout << "Listen failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Mini Redis TCP Server started!" << endl;
    cout << "Listening on 127.0.0.1:6379" << endl;

    SOCKET clientSocket = accept(serverSocket, nullptr, nullptr);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Accept failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!" << endl;

    char buffer[1024];
    string pendingData;

    while (true)
    {
        int bytesReceived = recv(clientSocket, buffer,
                                 sizeof(buffer), 0);

        if (bytesReceived <= 0)
            break;

        pendingData.append(buffer, bytesReceived);

        size_t newlinePosition;

        while ((newlinePosition = pendingData.find('\n'))
               != string::npos)
        {
            string command = pendingData.substr(0, newlinePosition);

            if (!command.empty() && command.back() == '\r')
                command.pop_back();

            pendingData.erase(0, newlinePosition + 1);

            string response = processCommand(command) + "\n";

            int bytesSent = send(clientSocket, response.c_str(),
                                 static_cast<int>(response.size()), 0);

            if (bytesSent == SOCKET_ERROR)
                break;
        }

        if (WSAGetLastError() != 0)
            break;
    }

    cout << "Client disconnected." << endl;

    closesocket(clientSocket);
    closesocket(serverSocket);

    WSACleanup();

    return 0;
}
