#pragma once

#include "Types.h"

typedef void* FileReadHandle;

typedef void* FileWriteHandle;

FileReadHandle FileOpenForRead(const Char* path);
FileWriteHandle FileOpenForWrite(const Char* path);
void FileClose(FileReadHandle file_handle);

U1 FileRead(FileReadHandle file_handle, Char* buffer, U4 buffer_size, U4* bytes_read);
U1 FileWrite(FileReadHandle file_handle, const Char* buffer, U4 buffer_size, U4* bytes_written);