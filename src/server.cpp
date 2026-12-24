
#include <iostream>
#include <unordered_map>
#include <string>
#include <sstream>
#include <algorithm>
#include <mutex>
#include <thread>

#include <cctype>
#include <system_error>

#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

// Shared database
unordered_map<string, string> database;

// Mutex for protecting shared database
mutex databaseMutex;

// Convert command to uppercase
string toUpper(string command)
{
    transform(command.begin(), command.end(),
              command.begin(),
              [](unsigned char c)
              {
                  return static_cast<char>(toupper(c));
              });

    return command;
}

// Process database commands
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

        {
            lock_guard<mutex> lock(databaseMutex);
            database[key] = value;
        }

        return "OK";
    }

    else if (command == "GET")
    {
        if (!(ss >> key))
            return "Error: Key is missing.";

        lock_guard<mutex> lock(databaseMutex);

        auto it = database.find(key);

        if (it != database.end())
            return it->second;

        return "(nil)";
    }

    else if (command == "DEL")
    {
        if (!(ss >> key))
            return "Error: Key is missing.";

        lock_guard<mutex> lock(databaseMutex);

        return to_string(database.erase(key));
    }

    else
    {
        return "Error: Unknown command.";
    }
}

// Send the complete response to a client
bool sendResponse(SOCKET clientSocket, const string& response)
{
    size_t totalSent = 0;

    while (totalSent < response.size())
    {
        int bytesSent = send(
            clientSocket,
            response.c_str() + totalSent,
            static_cast<int>(response.size() - totalSent),
            0
        );

        if (bytesSent == SOCKET_ERROR || bytesSent == 0)
            return false;

        totalSent += bytesSent;
    }

    return true;
}

// Handle an individual client
void handleClient(SOCKET clientSocket)
{
    cout << "Client connected! Socket: "
         << clientSocket << endl;

    char buffer[1024];
    string pendingData;

    bool connected = true;

    while (connected)
    {
        int bytesReceived = recv(
            clientSocket,
            buffer,
            sizeof(buffer),
            0
        );

        if (bytesReceived <= 0)
            break;

        pendingData.append(buffer, bytesReceived);

        size_t newlinePosition;

        while ((newlinePosition = pendingData.find('\n'))
               != string::npos)
        {
            string command =
                pendingData.substr(0, newlinePosition);

            if (!command.empty() && command.back() == '\r')
                command.pop_back();

            pendingData.erase(0, newlinePosition + 1);

            string response = processCommand(command) + "\n";

            if (!sendResponse(clientSocket, response))
            {
                connected = false;
                break;
            }
        }
    }

    cout << "Client disconnected. Socket: "
         << clientSocket << endl;

    closesocket(clientSocket);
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
        cout << "Bind failed: "
             << WSAGetLastError() << endl;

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

    // Continuously accept new clients
    while (true)
    {
        SOCKET clientSocket = accept(
            serverSocket,
            nullptr,
            nullptr
        );

        if (clientSocket == INVALID_SOCKET)
        {
            cout << "Accept failed: "
                 << WSAGetLastError() << endl;
            continue;
        }

        // Create a separate thread for this client
        try
        {
            thread clientThread(handleClient, clientSocket);

            // Allow the client thread to run independently
            clientThread.detach();
        }
        catch (const system_error& e)
        {
            cout << "Thread creation failed: "
                 << e.what() << endl;

            closesocket(clientSocket);
        }
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
