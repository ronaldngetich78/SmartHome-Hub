const express = require("express");
const WebSocket = require("ws");
const path = require("path");

const app = express();

// Serve the control page
app.use(express.static(path.join(__dirname, "public")));

const httpServer = app.listen(3000, "0.0.0.0", () => {
  console.log("HTTP + WebSocket server running on port 3000");
});

// WebSocket server
const wss = new WebSocket.Server({ server: httpServer });

let esp32 = null;

wss.on("connection", (ws, req) => {
  console.log("New client connected");

  ws.on("message", msg => {
    console.log("Received:", msg.toString());

    // If ESP32 sends hello, register it
    if (msg.toString() === "ESP32_HELLO") {
      esp32 = ws;
      console.log("ESP32 registered");
    }

    // If message comes from phone (browser)
    if (msg.toString() === "LED_ON" || msg.toString() === "LED_OFF") {
      if (esp32 && esp32.readyState === WebSocket.OPEN) {
        esp32.send(msg.toString());
      }
    }
    
    const text = msg.toString();

if (text === "PIN_HIGH" || text === "PIN_LOW") {
  wss.clients.forEach(client => {
    if (client.readyState === WebSocket.OPEN) {
      client.send(text);
    }
  });
  return;
}

// Relay pin state to all browsers
    if (text === "PIN_HIGH" || text === "PIN_LOW") {
      wss.clients.forEach(c => {
        if (c.readyState === WebSocket.OPEN) c.send(text);
      });
    }
  });
});