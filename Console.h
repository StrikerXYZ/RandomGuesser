#pragma once

#include "String.h"

void ConsoleLogStringView(StringView in_string_view);
void ConsoleLogString(String in_string_heap);
void ConsoleLogU8(U8 in_number);
int CountCommandLineArguments(const Char* in_command_line);