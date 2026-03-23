#include "MapString.h"
#include "Debug.h"

U4 HashFNV1A(StringView string)
{
	U4 hash = 2166136261u;

	for (U4 index = 0; index < string.size; ++index)
	{
		hash ^= (unsigned char)(string.buffer[index]);
		hash *= 16777619u;
	}

	return hash;
}

U4 MapHash(StringView key)
{
	return HashFNV1A(key);
}

void MapAdd(MapString* map, StringView key, StringView value)
{
	U4 hash = MapHash(key);

	DEBUG_RUNTIME_ASSERT(hash, "Expected: hash cannot be 0");
	DEBUG_RUNTIME_ASSERT(map->size < 1024, "Expected: map has space");

	U4 index = hash % 1024;

	while (map->keys[index])
	{
		index++;
	}

	map->keys[index] = hash;
	map->values[index] = value;

	map->size++;
}

U1 MapGet(MapString* map, StringView key, StringView* out_value)
{
	U4 hash = MapHash(key);

	DEBUG_RUNTIME_ASSERT(hash, "Expected: hash cannot be 0");

	U4 index = hash % 1024;

	while (map->keys[index] != 0)
	{
		if (map->keys[index] == hash)
		{
			*out_value = map->values[index];
			return 1;
		}
	}

	return 0;
}

U1 MapContains(MapString* map, StringView key)
{
	U4 hash = MapHash(key);

	DEBUG_RUNTIME_ASSERT(hash, "Expected: hash cannot be 0");

	U4 index = hash % 1024;

	while (map->keys[index] != 0)
	{
		if (map->keys[index] == hash)
		{
			return 1;
		}
	}

	return 0;
}
