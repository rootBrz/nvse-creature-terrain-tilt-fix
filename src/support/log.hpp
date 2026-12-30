#pragma once

void OpenLog();

// wsprintf formats, so no floats. Lines need their own "\n".
void Log(const char* format, ...);
