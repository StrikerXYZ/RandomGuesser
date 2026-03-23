#pragma once

#include "Types.h"
#include "String.h"
#include "Memory.h"

U8 ConsoleReadU8();
String ConsoleReadStringStack(char* buffer, U4 size);
String ConsoleReadStringHeap(Arena* arena, const U8 max_characters);