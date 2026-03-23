#pragma once

#include "Types.h"
#include "Memory.h"

typedef struct 
{
	U8 size;
	Char * buffer;
} String;

typedef struct
{
	U8 size;
	Char * buffer;
} StringStack;

typedef struct
{
	U8 size;
	Char const * buffer;
} StringView;

typedef struct {
	U8 raw;
} StringPacked;

U8 CStringSize(Char const* cstring);

// Packs C string pointer and size into a 64bit struct
void StringPack(char const* c_string, U2 size, StringPacked* string);
// Unpacks 64 bit struct into C string pointer and size
void StringUnpack(StringPacked string, char const** c_string, U2* size);

StringView StringViewCreate(const char * c_string);
String StringHeapCreate(Arena * arena, char * c_string);
StringView StringViewCreateFromString(String in_string);
String StringCreateFromString(Arena * in_arena, String in_string);
String StringCreateFromView(Arena * in_arena, StringView in_string_view);

U4 StringCountChar(String in_string, Char in_char);
U1 StringFindChar(String string, Char in_char, U8* out_index);
U1 StringSplit(String in_string, Char in_delimiter, String* out_strings, U4 in_count_strings);
void StringToUpperCase(String in_string);
void StringToLowerCase(String in_string);

StringView StringViewU8(U8 number, Char* buffer, U8 buffer_size);
