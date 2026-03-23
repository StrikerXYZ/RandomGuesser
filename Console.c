#include "Console.h"

#include "Platform.h"


void ConsoleLogStringView(StringView in_string_view)
{
	ConsoleLog(in_string_view.buffer, in_string_view.size);
}

void ConsoleLogString(String in_string_heap)
{
	ConsoleLog(in_string_heap.buffer, in_string_heap.size);
}

void ConsoleLogU8(U8 in_number)
{
	Char buffer[20];
	Char* buffer_pointer = buffer + 19;
	U2 string_size = 0;

	do
	{
		*buffer_pointer-- = (Char)('0' + (in_number % 10));
		in_number /= 10;
		string_size++;
	} while (in_number);

	ConsoleLog(buffer_pointer + 1, string_size);
}

int CountCommandLineArguments(const Char* in_command_line) {
	U4 count = 0;
	U1 in_arg = 0;
	while (*in_command_line) {
		if (*in_command_line == ' ' || *in_command_line == '\t') {
			in_arg = 0;
		}
		else if (!in_arg) {
			++count;
			in_arg = 1;
		}
		++in_command_line;
	}
	return count;
}

