#pragma once
#include "control.h"

void setupOutputPins();
bool startControlTask();
bool queueCommand(const Command& command);
bool getLatestState(Controller& state);
