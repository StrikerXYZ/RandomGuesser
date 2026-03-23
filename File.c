#include "File.h"

#include "Platform.h"
#include "Debug.h"

FileReadHandle FileOpenForRead(const Char* path)
{
	FileReadHandle read_handle = PlatformFileOpenForRead(path);
	DEBUG_RUNTIME_ASSERT(read_handle, "Expected: file opened successfully");
	return read_handle;
}

FileWriteHandle FileOpenForWrite(const Char* path)
{
	FileWriteHandle write_handle = PlatformFileOpenForWrite(path);
	DEBUG_RUNTIME_ASSERT(write_handle, "Expected: file opened successfully");
	return write_handle;
}

void FileClose(FileReadHandle file_handle)
{
	PlatformFileClose(file_handle);
}

U1 FileRead(FileReadHandle file_handle, Char* buffer, U4 buffer_size, U4* bytes_read)
{
	return PlatformFileRead(file_handle, buffer, buffer_size, bytes_read);
}

U1 FileWrite(FileWriteHandle write_handle, const Char* buffer, U4 buffer_size, U4* bytes_written)
{
	return PlatformFileWrite(write_handle, buffer, buffer_size, bytes_written);
}