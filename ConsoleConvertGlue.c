#include "Console.h"
#include "Convert.h"
#include "Platform.h"


String ConsoleReadStringStack(char* buffer, U4 size)
{
	String string;
	string.buffer = buffer;
	string.size = ConsoleRead(buffer, size);
	return string;
}

String ConsoleReadStringHeap(Arena* arena, const U8 max_characters)
{
	String string;

	// Read from console into buffer
	Char buffer[max_characters];
	string.size = ConsoleRead(buffer, max_characters);

	// Allocate memory in the arena and copy the string
	string.buffer = (Char*)ArenaAllocate(arena, string.size);
	MemoryCopy(string.buffer, buffer, string.size);

	return string;
}

U8 ConsoleReadU8()
{
	const U8 max_characters = 20; //Max number is 18,446,744,073,709,551,615 (20 digits)
	Char buffer[max_characters];
	U4 bytes_read = ConsoleRead(buffer, max_characters);
	return ConvertU8(buffer, bytes_read);
}