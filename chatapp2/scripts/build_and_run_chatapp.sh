#!/bin/bash

set -e

# Go to project root
cd "$(dirname "$0")/.."

# Ask user for number of clients
read -p "Enter number of clients to launch: " NUM_CLIENTS
if ! [[ "$NUM_CLIENTS" =~ ^[0-9]+$ ]]; then
    echo "Invalid number. Using 2 clients."
    NUM_CLIENTS=2
fi

# Create build folder if not exists
mkdir -p build
cd build

echo "Compiling chat_server..."
g++ -std=c++17 -I/opt/homebrew/opt/boost/include ../chatServer/async_server.cpp -o chat_server

echo "Compiling chat_client..."
g++ -std=c++17 -I/opt/homebrew/opt/boost/include ../chatClient/async_client.cpp -o chat_client

# Move binaries to /usr/local/bin for global access
echo "Moving binaries to /usr/local/bin..."
sudo cp chat_server /usr/local/bin/
sudo cp chat_client /usr/local/bin/

echo "Build complete! Launching server and $NUM_CLIENTS client(s)..."

# Open server in new Terminal
osascript <<EOT
tell application "Terminal"
    do script "chat_server"
end tell
EOT

# Open specified number of clients
for i in $(seq 1 $NUM_CLIENTS); do
osascript <<EOT
tell application "Terminal"
    do script "chat_client"
end tell
EOT
done

echo "Server and $NUM_CLIENTS client(s) launched. You can chat now!"
