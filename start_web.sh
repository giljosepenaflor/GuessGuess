#!/bin/bash

# Compile server if it doesn't exist or source is newer
if [ ! -f server ] || [ server.c -nt server ]; then
    echo "Compiling server..."
    gcc -pthread -o server server.c
fi

# Kill existing server if running (optional, but good for clean start)
pkill -f "./server"

# Start C Server in background
echo "Starting C Server..."
./server &
SERVER_PID=$!

# Wait for server to start
sleep 1

# Start Web Server
echo "Starting Web Server..."
cd web
npm start

# Cleanup on exit
kill $SERVER_PID
