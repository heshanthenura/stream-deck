#pragma once

typedef void (*EncoderHandler)(bool clockwise);

void initEncoder();
void updateEncoder();
void setEncoderHandler(EncoderHandler h);
