#pragma once

#include "Types.h"
#include "File.h"

void Startup(U4 argc, Char** argv);

void Debug_Breakpoint();

void ConsoleLog(const Char* data, U4 size);

U8 ConsoleLogFile(FileReadHandle file_handle);

U4 ConsoleRead(const Char* data, U4 size);

U4 ConsolePeek();

void ConsoleClear();

const Char* GetCommandLineArgs();

void ReservePages(Binary** memory_ptr, U4 size);

void CommitPages(Binary* memory_ptr, U4 size);

FileReadHandle PlatformFileOpenForRead(const Char* path);
FileWriteHandle PlatformFileOpenForWrite(const Char* path);
void PlatformFileClose(FileReadHandle file_handle);
U1 PlatformFileRead(FileReadHandle file_handle, Char* buffer, U4 buffer_size, U4* bytes_read);
U1 PlatformFileWrite(FileWriteHandle file_handle, const Char* buffer, U4 buffer_size, U4* bytes_written);