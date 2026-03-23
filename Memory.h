#pragma once

#include "Types.h"

typedef struct {
	U4 max_size;
	U4 used_size;
	Binary* memory;
} Arena;

Arena ArenaCreate(U4 max_size);

Binary* ArenaAllocate(Arena* arena_handle, U4 request_size);

void MemoryCopy(void* destination, void const* source, U4 size);