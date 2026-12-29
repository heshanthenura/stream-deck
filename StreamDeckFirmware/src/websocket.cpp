#include <Arduino.h>
#include <WebSocketsServer.h>
#include "websocket.h"
#include "log.h"

static WebSocketsServer* ws = nullptr;
static WsMessageHandler handler = nullptr;
static uint8_t clientCount = 0;

static void onEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t len) {
  switch (type) {
    case WStype_CONNECTED:
      clientCount++;
      logPrintf("[ws] client %u connected", num);
      ws->sendTXT(num, "{\"t\":\"hello\"}");
      break;

    case WStype_DISCONNECTED:
      if (clientCount > 0) clientCount--;
      logPrintf("[ws] client %u disconnected", num);
      break;

    case WStype_TEXT:
      logPrintf("[ws] %.*s", (int)len, (const char*)payload);
      if (handler) handler((const char*)payload, len);
      break;

    default:
      break;
  }
}

void initWebsocket(uint16_t port) {
  ws = new WebSocketsServer(port);
  ws->begin();
  ws->onEvent(onEvent);
  ws->enableHeartbeat(15000, 3000, 2);
  logPrintf("[ws] listening on port %u", port);
}

void loopWebsocket() {
  if (ws) ws->loop();
}

void setWebsocketHandler(WsMessageHandler h) {
  handler = h;
}

void sendWebsocket(const char* msg) {
  if (ws && clientCount > 0) ws->broadcastTXT(msg);
}

bool websocketHasClient() {
  return clientCount > 0;
}