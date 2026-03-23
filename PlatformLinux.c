#include "Types.h"

#if PLATFORM_LINUX

#include "Platform.h"

#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h> // file

int main(int argc, char** argv)
{
	Startup(argc, argv);
	return 0;
}

void Debug_Breakpoint()
{
	__builtin_trap();
}

void ExitProcess(U8 exit_code)
{
    /*__asm__ volatile (
        "mov $60, %%rax\n"
        "mov %0, %%rdi\n"
        "syscall\n"
        :
        : "r"(exit_code)
        : "%rax", "%rdi"
    );*/
    exit(exit_code);
}

void ConsoleLog(const Char* data, U4 size)
{
	write( STDOUT_FILENO, data, size);
}

U4 ConsoleRead(const Char* data, U4 size)
{
    U4 bytes_read = read(STDIN_FILENO, (void *)data, size);
	return bytes_read;
}

void ConsoleClear()
{
	write(STDOUT_FILENO, "\033[2J\033[H", 7);
}

FileReadHandle PlatformFileOpenForRead(const Char* path)
{
	S4 file_read_handle = open(path, O_RDONLY);
	if (file_read_handle < 0)
	{
		Debug_Breakpoint();
		return NULL;
	}
	return (void*)(U8)file_read_handle;
}

void PlatformFileClose(FileReadHandle file_handle)
{
	close((S4)(U8)file_handle);
}

U1 PlatformFileRead(FileReadHandle file_handle, Char* buffer, U4 buffer_size, U4* bytes_read)
{
    *bytes_read = read((S4)(U8)file_handle, buffer, buffer_size);
	if (*bytes_read > 0)
	{
		return *bytes_read;
	}

	Debug_Breakpoint();
	return 0;
}

FileWriteHandle PlatformFileOpenForWrite(const Char* path)
{
	S4 file_write_handle = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (file_write_handle < 0)
	{
		Debug_Breakpoint();
		return NULL;
	}
	return (void *)(U8)file_write_handle;
}

U1 PlatformFileWrite(FileWriteHandle file_handle, const Char* buffer, U4 buffer_size, U4* bytes_written)
{
    *bytes_written = write((S4)(U8)file_handle, buffer, buffer_size);
	if(*bytes_written > 0)
    {
		return *bytes_written;
	}

	Debug_Breakpoint();
	return 0;
}


#include <sys/mman.h>
void ReservePages(Binary** memory_ptr, U4 size)
{
	*memory_ptr = (Binary*)mmap(0, size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (*memory_ptr == MAP_FAILED)
	{
		Debug_Breakpoint();
		ExitProcess(1);
	}
}
void CommitPages(Binary* memory_ptr, U4 size)
{
	if (mprotect(memory_ptr, size, PROT_READ | PROT_WRITE) != 0)
	{
		Debug_Breakpoint();
		ExitProcess(1);
	}
}

#endif
