const express = require("express");
const WebSocket = require("ws");
const path = require("path");

const app = express();

// Serve frontend
app.use(express.static(path.join(__dirname, "public")));

const httpServer = app.listen(3000, "0.0.0.0", () => {
  console.log("HTTP + WebSocket server running on port 3000");
});

const wss = new WebSocket.Server({ server: httpServer });

let esp32 = null;

wss.on("connection", (ws) => {
  console.log("New client connected");

  ws.on("message", (msg) => {
    const text = msg.toString();
    console.log("Received:", text);

    // ESP32 registration
    if (text === "ESP32_HELLO") {
      esp32 = ws;
      console.log("ESP32 registered");
      return;
    }

    // Toggle commands from browser → forward to ESP32
    if (text.startsWith("TOGGLE_")) {
      if (esp32 && esp32.readyState === WebSocket.OPEN) {
        esp32.send(text);
      }
    }

    // STATE UPDATES (switches + power states)
    if (
      text.startsWith("STATE_") ||
      text.startsWith("SOLAR_") ||
      text.startsWith("UTILITY_")
    ) {
      // Broadcast to all browsers
      wss.clients.forEach((client) => {
        if (client !== esp32 && client.readyState === WebSocket.OPEN) {
          client.send(text);
        }
      });
    }
  });

  ws.on("close", () => {
    if (ws === esp32) {
      console.log("ESP32 disconnected");
      esp32 = null;
    } else {
      console.log("Browser disconnected");
    }
  });
});
