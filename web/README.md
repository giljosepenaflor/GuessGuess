# GuessGuess Web Interface 🇵🇭

This is a modern, Pinoy-themed web interface for the GuessGuess game.

## Features
- **Pinoy Theme**: Colors and design inspired by the Philippines.
- **Real-time**: Connects directly to the C server via WebSockets.
- **Responsive**: Works on desktop and mobile.

## Prerequisites
- Node.js installed.
- GCC (to compile the C server).

## How to Run

1. **Easy Start**:
   Run the helper script from the root directory:
   ```bash
   ./start_web.sh
   ```
   This will compile the server, start it, and start the web server.

2. **Manual Start**:
   - Start the C server:
     ```bash
     ./server
     ```
   - In a new terminal, start the web server:
     ```bash
     cd web
     npm install
     npm start
     ```

3. **Play**:
   Open your browser and go to [http://localhost:3000](http://localhost:3000).
