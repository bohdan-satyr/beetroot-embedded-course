#include "Console.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>

void Console::begin()
{
    io.println("I2C clock console. Type HELP");
}

void Console::poll()
{
    while (io.available() > 0) {
        const char c = (char)io.read();

        if (c == '\r' || c == '\n') {  // кінець рядка (CR, LF або CRLF)
            if (overflow) {
                io.println("ERR: line too long");
            }
            else if (len > 0) {
                buf[len] = '\0';
                handleLine(buf);
            }
            len = 0;
            overflow = false;
        }
        else if (c == '\b' || c == 0x7F) {  // Backspace
            if (len > 0) {
                len--;
            }
        }
        else if (len < sizeof(buf) - 1) {
            buf[len++] = c;
        }
        else {
            overflow = true;
        }
    }
}

void Console::handleLine(char* line)
{
    while (*line == ' ' || *line == '\t') {
        line++;
    }
    if (*line == '\0') {
        return;
    }

    // відокремлюємо команду від аргументів
    char* args = line;
    while (*args && *args != ' ' && *args != '\t') {
        args++;
    }
    if (*args) {
        *args++ = '\0';
        while (*args == ' ' || *args == '\t') {
            args++;
        }
    }

    if (strcasecmp(line, "GET") == 0) {
        cmdGet();
    }
    else if (strcasecmp(line, "SET") == 0) {
        cmdSet(args);
    }
    else if (strcasecmp(line, "STREAM") == 0) {
        cmdStream(args);
    }
    else if (strcasecmp(line, "HELP") == 0) {
        cmdHelp();
    }
    else {
        io.println("ERR: unknown command, type HELP");
    }
}

void Console::cmdGet()
{
    if (handler.printStatus) {
        handler.printStatus(io);
    }
    else {
        io.println("ERR: GET not available");
    }
}

void Console::cmdSet(const char* args)
{
    int Y, M, D, h, m, s;
    char tail;
    // 7-й елемент потрібен лише для виявлення зайвих символів у кінці
    const int n = sscanf(args, "%d-%d-%d %d:%d:%d %c", &Y, &M, &D, &h, &m, &s, &tail);
    if (n != 6) {
        io.println("ERR: usage SET YYYY-MM-DD HH:MM:SS");
        return;
    }

    if (Y < 2000 || Y > 2099 || M < 1 || M > 12 || D < 1 || D > 31 || h < 0 || h > 23 || m < 0 || m > 59 || s < 0 || s > 59) {
        io.println("ERR: value out of range (year 2000..2099)");
        return;
    }

    DateTime dt{};
    dt.year = (uint16_t)Y;
    dt.month = (uint8_t)M;
    dt.day = (uint8_t)D;
    dt.hour = (uint8_t)h;
    dt.minute = (uint8_t)m;
    dt.second = (uint8_t)s;

    if (!dt.isValid()) {
        io.println("ERR: no such date");
        return;
    }
    dt.weekday = DateTime::calcWeekday(dt.year, dt.month, dt.day);

    if (handler.setDateTime && handler.setDateTime(dt)) {
        io.println("OK");
    }
    else {
        io.println("ERR: RTC write failed");
    }
}

void Console::cmdStream(const char* args)
{
    if (strcasecmp(args, "ON") == 0) {
        stream = true;
        io.println("OK stream on");
    }
    else if (strcasecmp(args, "OFF") == 0) {
        stream = false;
        io.println("OK stream off");
    }
    else {
        io.println("ERR: usage STREAM ON|OFF");
    }
}

void Console::cmdHelp()
{
    io.println("Commands:");
    io.println("  GET                          print date, time, T, H, P");
    io.println("  SET YYYY-MM-DD HH:MM:SS      set RTC date and time");
    io.println("  STREAM ON|OFF                print status every second");
    io.println("  HELP                         this help");
}