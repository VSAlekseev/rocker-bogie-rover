#pragma once

// Wi-Fi + HTTP/WebSocket (esp_http_server from ESP-IDF, no external libraries).
// The server runs in its own task and doesn't block loop(). The camera's
// MJPEG stream runs on a separate port (81).
namespace Net {
bool begin();     // true = network is up
void loop();      // access point watchdog
void report();    // heartbeat to the log
}
