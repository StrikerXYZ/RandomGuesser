#include "Convert.h"

U8 ConvertU8(Char const * buffer, U4 size)
{
	U8 result = 0;

	for (U4 i = 0; i < size; ++i)
	{
		Char value = buffer[i];

		if (value < '0' || value > '9')
		{
			return result;
		}
		result = result * 10 + (value - '0');
	}

	return result;
}
