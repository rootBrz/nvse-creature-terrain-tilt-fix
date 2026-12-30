#include "support/log.hpp"

#include <cstdarg>

namespace {

FILE* gLog;

} // namespace

// Not a global constructor: the DLL has no CRT start-up to run one.
void OpenLog() {
    CreateDirectoryA("logs", nullptr);
    gLog = fopen("logs\\CreatureTerrainTiltFix.log", "w");
}

// wvsprintfA, not vfprintf: MinGW's printf family needs CRT start-up this DLL lacks.
void Log(const char* format, ...) {
    if (!gLog)
        return;
    char line[1024];
    va_list args;
    va_start(args, format);
    wvsprintfA(line, format, args);
    va_end(args);
    fputs(line, gLog);
    fflush(gLog);
}
