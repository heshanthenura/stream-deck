#pragma once

#include <Arduino.h>

typedef void (*WsMessageHandler)(const char* msg, size_t len);

void initWebsocket(uint16_t port = 81);
void loopWebsocket();                       
void setWebsocketHandler(WsMessageHandler h);
void sendWebsocket(const char* msg);        
bool websocketHasClient();