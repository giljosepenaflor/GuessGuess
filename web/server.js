const express = require('express');
const http = require('http');
const WebSocket = require('ws');
const net = require('net');
const path = require('path');

const app = express();
const server = http.createServer(app);
const wss = new WebSocket.Server({ server });

const C_SERVER_PORT = 55000;
const C_SERVER_HOST = '127.0.0.1';
const WEB_PORT = 3000;

app.use(express.static(path.join(__dirname, 'public')));

wss.on('connection', (ws) => {
    console.log('New WebSocket connection');

    const tcpClient = new net.Socket();
    let buffer = '';

    tcpClient.connect(C_SERVER_PORT, C_SERVER_HOST, () => {
        console.log('Connected to C server');
    });

    tcpClient.on('data', (data) => {
        buffer += data.toString();
        let lines = buffer.split('\n');
        buffer = lines.pop(); // Keep the last incomplete line

        for (const line of lines) {
            if (line.trim()) {
                try {
                    // Validate JSON before sending
                    JSON.parse(line);
                    ws.send(line);
                } catch (e) {
                    console.error('Invalid JSON from C server:', line);
                }
            }
        }
    });

    tcpClient.on('close', () => {
        console.log('C server connection closed');
        ws.close();
    });

    tcpClient.on('error', (err) => {
        console.error('C server error:', err.message);
        ws.close();
    });

    ws.on('message', (message) => {
        try {
            const msg = message.toString();
            // Ensure it's valid JSON
            JSON.parse(msg);
            // Append newline for C server framing
            tcpClient.write(msg + '\n');
        } catch (e) {
            console.error('Invalid JSON from WebSocket:', message);
        }
    });

    ws.on('close', () => {
        console.log('WebSocket closed');
        tcpClient.end();
    });
});

server.listen(WEB_PORT, () => {
    console.log(`Web server running on http://localhost:${WEB_PORT}`);
});
