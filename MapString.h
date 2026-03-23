#pragma once

#include "String.h"

typedef struct
{
	U4 keys[1024];
	StringView values[1024];
	U4 size;
} MapString;


U4 HashFNV1A(StringView string);

U4 MapHash(StringView key);
void MapAdd(MapString* map, StringView key, StringView value);
U1 MapGet(MapString* map, StringView key, StringView* out_value);
U1 MapContains(MapString* map, StringView key);