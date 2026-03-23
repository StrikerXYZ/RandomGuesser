#include "Types.h"

#if PLATFORM_WINDOWS

#include "Platform.h"

typedef void* Handle;
typedef U4 DWord;
typedef U2 Word;
typedef S4 Bool;

#define STD_OUTPUT_HANDLE ((DWord)-11)
#define STD_INPUT_HANDLE ((DWord)-10)

extern void ExitProcess(DWord code);
int main(int argc, char** argv)
{
	Startup(argc, argv);
	ExitProcess(0);
}

void Debug_Breakpoint()
{
	__debugbreak();
}

extern Handle GetStdHandle(DWord handle);
extern int WriteFile(Handle hFile, const Char* buffer, DWord size, DWord* written, void* unused);
void ConsoleLog(const Char* data, U4 size)
{
	Handle handle = GetStdHandle(STD_OUTPUT_HANDLE);
	DWord written;
	WriteFile(handle, data, size, &written, NULL);
}


extern int ReadFile(Handle hFile, const Char* buffer, DWord size, DWord* read, void* unused);
U4 ConsoleRead(const Char* data, U4 size)
{
	Handle handle = GetStdHandle(STD_INPUT_HANDLE);

	DWord bytes_read = 0;
	ReadFile(handle, data, size, &bytes_read, NULL);

	return bytes_read;
}

#define GENERIC_READ 0x80000000
#define GENERIC_WRITE 0x40000000
#define FILE_SHARE_NONE 0
#define OPEN_EXISTING 3
#define CREATE_ALWAYS 2
#define FILE_ATTRIBUTE_NORMAL 0x80
#define INVALID_HANDLE_VALUE ((Handle)(-1))
#define CREATE_NO_WINDOW 0x08000000
#define INFINITE 0xFFFFFFFF
#define STARTF_USESTDHANDLES 0x00000100
typedef struct
{
	DWord cb;
	Char* lpReserved;
	Char* lpDesktop;
	Char* lpTitle;
	DWord dwX;
	DWord dwY;
	DWord dwXSize;
	DWord dwYSize;
	DWord dwXCountChars;
	DWord dwYCountChars;
	DWord dwFillAttribute;
	DWord dwFlags;
	U2    wShowWindow;
	U2    cbReserved2;
	void* lpReserved2;
	Handle hStdInput;
	Handle hStdOutput;
	Handle hStdError;
} STARTUPINFOA;

typedef struct
{
	Handle hProcess;
	Handle hThread;
	DWord  dwProcessId;
	DWord  dwThreadId;
} PROCESS_INFORMATION;

typedef struct
{
	DWord nLength;
	void* lpSecurityDescriptor;
	Bool bInHeritHandle;
} SECURITY_ATTRIBUTES;

extern Handle CreateFileA(const Char* filename, DWord desired_access, DWord share_mode, void* security_attributes, DWord creation_disposition, DWord flags_and_attributes, void* template_file);
extern Bool CreateProcessA(const Char* application_name, Char* command_line, void* process_attributes, void* thread_attributes, 
	Bool inherit_handles, DWord creation_flags, void* environment, const Char* current_directory, 
	void* startup_info, // STARTUPINFOA*
	void* process_information // PROCESS_INFORMATION*
);
extern DWord WaitForSingleObject(Handle handle, DWord milliseconds);
extern Bool CloseHandle(Handle handle);
extern DWord GetLastError();
U8 ConsoleLogFile(Handle file_handle)
{
	Handle output_handle = GetStdHandle(STD_OUTPUT_HANDLE);

	U8 total_bytes_parsed = 0;

	const U4 buffer_size = 4096u;
	Char buffer[buffer_size];
	DWord bytes_read;
	DWord bytes_written;
	while (ReadFile(file_handle, buffer, buffer_size, &bytes_read, NULL) && bytes_read)
	{
		total_bytes_parsed += bytes_read;
		if (!WriteFile(output_handle, buffer, bytes_read, &bytes_written, NULL) || bytes_written != bytes_read)
		{
			Debug_Breakpoint();
			CloseHandle(file_handle);
			return 0;
		}
	}

	return total_bytes_parsed;
}

FileReadHandle PlatformFileOpenForRead(const Char* path)
{
	FileReadHandle file_read_handle = CreateFileA(path, GENERIC_READ, FILE_SHARE_NONE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (file_read_handle == INVALID_HANDLE_VALUE)
	{
		Debug_Breakpoint();
		return NULL;
	}
	return file_read_handle;
}

void PlatformFileClose(FileReadHandle file_handle)
{
	CloseHandle(file_handle);
}

U1 PlatformFileRead(FileReadHandle file_handle, Char* buffer, U4 buffer_size, U4* bytes_read)
{
	if (ReadFile(file_handle, buffer, buffer_size, bytes_read, NULL))
	{
		return *bytes_read;
	}

	Debug_Breakpoint();
	return 0;
}

FileWriteHandle PlatformFileOpenForWrite(const Char* path)
{
	FileWriteHandle file_write_handle = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_NONE, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (file_write_handle == INVALID_HANDLE_VALUE)
	{
		Debug_Breakpoint();
		return NULL;
	}
	return file_write_handle;
}

U1 PlatformFileWrite(FileWriteHandle file_handle, const Char* buffer, U4 buffer_size, U4* bytes_written)
{
	if (WriteFile(file_handle, buffer, buffer_size, bytes_written, NULL))
	{
		return *bytes_written;
	}

	Debug_Breakpoint();
	return 0;
}

extern int PeekNamedPipe(
	Handle hNamedPipe,
	void* buffer,
	DWord bufferSize,
	DWord* bytesRead,
	DWord* bytesAvailable,
	DWord* bytesLeft
);
U4 ConsolePeek()
{
	Handle handle = GetStdHandle(STD_INPUT_HANDLE);
	DWord bytes_available = 0;
	PeekNamedPipe(handle, NULL, 0, NULL, &bytes_available, NULL);
	return bytes_available;
}


typedef struct {
	S2 X;
	S2 Y;
} Coord;
typedef struct {
	Coord size;
	Coord cursor_position;
	Word  attributes;
	struct {
		S2 left;
		S2 top;
		S2 right;
		S2 bottom;
	} window;
	Coord maximum_window_size;
} ConsoleScreenBufferInfo;
extern Bool GetConsoleScreenBufferInfo(
	Handle,
	ConsoleScreenBufferInfo*
);
extern Bool FillConsoleOutputCharacterA(
	Handle,
	char,
	DWord,
	Coord,
	DWord*
);
extern Bool FillConsoleOutputAttribute(
	Handle,
	Word,
	DWord,
	Coord,
	DWord*
);
extern Bool SetConsoleCursorPosition(
	Handle,
	Coord
);
void ConsoleClear()
{
	Handle handle = GetStdHandle(STD_OUTPUT_HANDLE);

	ConsoleScreenBufferInfo buffer_info;

	if (!GetConsoleScreenBufferInfo(handle, &buffer_info))
	{
		// Note: Not buffering to console
		return;
	}

	DWord written;
	Coord home_position = { 0, 0 };
	DWord char_count = buffer_info.size.X * buffer_info.size.Y;

	FillConsoleOutputCharacterA(handle, ' ', char_count, home_position, &written);
	FillConsoleOutputAttribute(handle, buffer_info.attributes, char_count, home_position, &written);
	SetConsoleCursorPosition(handle, home_position);
}

#define MEM_RESERVE 0x2000
#define MEM_COMMIT  0x1000
#define PAGE_NOACCESS 0x01
#define PAGE_READWRITE 0x04
extern void* VirtualAlloc(void* lpAddress, unsigned long dwSize, unsigned long flAllocationType, unsigned long flProtect);
void ReservePages(Binary** memory_ptr, U4 size)
{
	*memory_ptr = (Binary*)VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_NOACCESS);
	if (!*memory_ptr)
	{
		Debug_Breakpoint();
		ExitProcess(1);
	}
}
void CommitPages(Binary* memory_ptr, U4 size)
{
	if (!VirtualAlloc(memory_ptr, size, MEM_COMMIT, PAGE_READWRITE))
	{
		Debug_Breakpoint();
		ExitProcess(1);
	}
}

#endif