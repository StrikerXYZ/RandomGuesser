#include "Memory.h"

#include "Platform.h"

Arena ArenaCreate(U4 max_size)
{
	Arena arena;
	arena.max_size = max_size;
	arena.used_size = 0;
	ReservePages(&arena.memory, max_size);
	return arena;
}

Binary* ArenaAllocate(Arena* arena, U4 request_size)
{
	U4 old_size = arena->used_size;
	U4 new_size = old_size + request_size;

	if (arena->max_size < new_size)
	{
		Debug_Breakpoint();
	}
	arena->used_size = new_size;
	CommitPages(arena->memory, arena->used_size);

	return arena->memory + old_size;
}

void MemoryCopy(void* destination, void const* source, U4 size)
{
	Binary* destination_bytes = (Binary*)destination;
	Binary const* source_bytes = (Binary const*)source;
	for (U4 i = 0; i < size; ++i) {
		destination_bytes[i] = source_bytes[i];
	}
}