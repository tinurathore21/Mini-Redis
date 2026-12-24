# Mini Redis

A lightweight, in-memory key-value database built from scratch using C++.

## Features

- **SET** – Insert or update key-value pairs.
- **GET** – Retrieve values using keys.
- **DEL** – Delete stored keys.
- Case-insensitive commands.
- Supports values containing spaces.
- Basic input validation and error handling.

## Tech Stack

- C++17
- `std::unordered_map`
- GCC (MSYS2 UCRT64)

## Run Locally

Compile:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic src/main.cpp -o mini-redis.exe
```

Run:

```powershell
.\mini-redis.exe
```

## Example

```text
redis> SET name Tinu
OK

redis> GET name
Tinu

redis> DEL name
1
```

## Roadmap

- [x] In-memory key-value storage
- [X] TCP server and networking
- [ ] Multiple client support
- [ ] Key expiration (TTL)
- [ ] Persistence
- [ ] LRU eviction and RESP protocol

## Status

Stage 1 completed. 
Stage 2 completed.Currently under development.
