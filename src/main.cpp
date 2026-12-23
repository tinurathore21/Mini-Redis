
#include <iostream>
#include <unordered_map>
#include <string>
#include <sstream>
#include <algorithm>
#include <cctype>

using namespace std;

// Our in-memory database
unordered_map<string, string> database;

// Convert command to uppercase
string toUpper(string command)
{
    transform(command.begin(), command.end(),
              command.begin(), ::toupper);

    return command;
}

int main()
{
    string input;

    cout << "==============================" << endl;
    cout << "       MINI REDIS v1.0        " << endl;
    cout << "==============================" << endl;

    cout << "In-memory database started!" << endl;
    cout << "Available commands: SET, GET, DEL, EXIT" << endl;

    while (true)
    {
        cout << "\nredis> ";

        // Read complete input line
        if (!getline(cin, input))
        {
            break;
        }

        stringstream ss(input);

        string command, key, value;

        ss >> command;

        // Ignore empty input
        if (command.empty())
        {
            continue;
        }

        command = toUpper(command);

        // EXIT command
        if (command == "EXIT")
        {
            cout << "Goodbye!" << endl;
            break;
        }

        // SET command
        else if (command == "SET")
        {
            if (!(ss >> key))
            {
                cout << "Error: Key is missing." << endl;
                continue;
            }

            getline(ss, value);

            // Remove leading spaces from value
            size_t start = value.find_first_not_of(" \t");

            if (start == string::npos)
            {
                cout << "Error: Value is missing." << endl;
                continue;
            }

            value = value.substr(start);

            database[key] = value;

            cout << "OK" << endl;
        }

        // GET command
        else if (command == "GET")
        {
            if (!(ss >> key))
            {
                cout << "Error: Key is missing." << endl;
                continue;
            }

            auto it = database.find(key);

            if (it != database.end())
            {
                cout << it->second << endl;
            }
            else
            {
                cout << "(nil)" << endl;
            }
        }

        // DEL command
        else if (command == "DEL")
        {
            if (!(ss >> key))
            {
                cout << "Error: Key is missing." << endl;
                continue;
            }

            size_t deleted = database.erase(key);

            cout << deleted << endl;
        }

        // Invalid command
        else
        {
            cout << "Error: Unknown command." << endl;
        }
    }

    return 0;
}
