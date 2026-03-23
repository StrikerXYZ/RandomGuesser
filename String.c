#include "String.h"
#include "Memory.h"
#include "Debug.h"

U8 CStringSize(Char const * cstring)
{
	U8 result = 0;
	while (cstring[result] != '\0')
		++result;
	return result;
}

void StringPack(char const* c_string, U2 size, StringPacked* string)
{
	string->raw = ((0xFFFFFFFFFFFF & (U8)(c_string)) | ((U8)(size) << 48));
}

void StringUnpack(StringPacked string, char const** c_string, U2* size)
{
	*c_string = (char const*)(0xFFFFFFFFFFFF & string.raw);
	*size = (U2)(string.raw >> 48);
}

StringView StringViewCreate(const char * c_string)
{
	StringView result;
	result.size = CStringSize(c_string);
	result.buffer = c_string;
	return result;
}

String StringHeapCreate(Arena * arena, char * c_string)
{
	String result;
	result.size = CStringSize(c_string);

	// Allocate memory in the arena and copy the string
	result.buffer = (Char*)ArenaAllocate(arena, result.size);
	MemoryCopy(result.buffer, c_string, result.size);

	return result;
}

StringView StringViewCreateFromString(String string)
{
	StringView string_view;
	MemoryCopy(&string_view, &string, sizeof(string));
	return string_view;
}

String StringCreateFromView(Arena* arena, StringView string_view)
{
	String string;
	string.size = string_view.size;

	// Allocate memory in the arena and copy the string
	string.buffer = (Char*)ArenaAllocate(arena, string.size);
	MemoryCopy(&string.buffer, &string.buffer, string.size);

	return string;
}

String StringCreateFromString(Arena* arena, String string_heap)
{
	String string;
	string.size = string_heap.size;

	// Allocate memory in the arena and copy the string
	string.buffer = (Char*)ArenaAllocate(arena, string.size);
	MemoryCopy(&string.buffer, &string.buffer, string.size);

	return string;
}

void StringToUpperCase(String string)
{
	Char upper_offset = 'A' - 'a';

	// Convert to upper case
	for (U4 i = 0; i < string.size; ++i)
	{
		Char character = string.buffer[i];
		if (character >= 'a' && character <= 'z')
		{
			string.buffer[i] = character + upper_offset;
		}
	}
}

void StringToLowerCase(String string)
{
	Char lower_offset = 'a' - 'A';

	// Convert to lower case
	for (U4 i = 0; i < string.size; ++i)
	{
		U1 character = string.buffer[i];
		if (character >= 'A' && character <= 'Z')
		{
			string.buffer[i] = character + lower_offset;
		}
	}
}

U4 StringCountChar(String string, Char in_char)
{
	U4 count = 0;
	for (U4 i = 0; i < string.size; ++i)
	{
		count += (string.buffer[i] == in_char);
	}
	return count;
}

U1 StringFindChar(String string, Char in_char, U8* out_index)
{
	for (U4 i = 0; i < string.size; ++i)
	{
		if (string.buffer[i] == in_char)
		{
			*out_index = i;
			return 1;
		}
	}
	*out_index = string.size;
	return 0;
}

U1 StringSplit(String in_string, Char in_delimiter, String* out_strings, U4 in_count_strings)
{
	U1 result = 1;
	U4 strings_index = 0;

	for (; strings_index < in_count_strings; ++strings_index)
	{
		U4 start_index = (strings_index == 0)? 0 : out_strings[strings_index - 1].size + 1;
		in_string.buffer += start_index;
		in_string.size -= start_index;
		out_strings[strings_index].buffer = in_string.buffer;
		if (!StringFindChar(in_string, in_delimiter, &out_strings[strings_index].size))
		{
			result = (strings_index + 1 == in_count_strings);
			break;
		}
	}

	return result;
}

StringView StringViewU8(U8 number, Char* buffer, U8 buffer_size)
{
	Char* buffer_pointer = buffer + buffer_size - 1;
	U2 string_size = 0;

	do
	{
		*buffer_pointer-- = (Char)('0' + (number % 10));
		number /= 10;
		string_size++;
		DEBUG_RUNTIME_ASSERT(string_size < buffer_size, "Expected: enough size provided to generate character sequence");
	} while (number);

	StringView result;
	result.buffer = buffer_pointer + 1;
	result.size = string_size;
	return result;
}
