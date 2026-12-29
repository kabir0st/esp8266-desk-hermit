#pragma once
#include "pomodoro.h"

void webBegin(Pomodoro& timer);
void webLoop();
// Set when a finished session could not be saved, so the page can say so.
extern bool saveFailed;
