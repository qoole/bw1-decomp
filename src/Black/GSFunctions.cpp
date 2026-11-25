#include "GSFunctions.h"

#include <string.h> /* For strcpy, strlen, strncpy */

// BW1W120 00598e20 BW1M119 inlined
void QuartToTrip(const char* in, char* out, int count);
// BW1W120 00598e70 BW1M119 inlined
void TripToQuart(const char* in, char* out, int count);

void QuartToTrip(const char* in, char* out, int count)
{
	out[0] = (in[0] << 2) | (in[1] >> 4);
	if (count > 1)
	{
		out[1] = (in[1] << 4) | (in[2] >> 2);
	}
	if (count > 2)
	{
		out[2] = (in[2] << 6) | in[3];
	}
}

void TripToQuart(const char* in, char* out, int count)
{
	unsigned char block[3];
	int           i;
	for (i = 0; i < count; i++)
	{
		block[i] = in[i];
	}
	while (i < 3)
	{
		block[i] = 0;
		i++;
	}
	out[0] = block[0] >> 2;
	out[1] = ((block[0] & 3) << 4) | (block[1] >> 4);
	out[2] = ((block[1] & 0xf) << 2) | (block[2] >> 6);
	out[3] = block[2] & 0x3f;
}

void GSFunctions::Decode(char* in, char* out, int* out_length)
{
	int   decoded = -1;
	int   length = strlen(in);
	char* start = in;
	for (; *in != '\0'; in++)
	{
		if (*in == '_')
		{
			*in = '\0';
			if (decoded == -1)
			{
				decoded = (in - start) / 4 * 3 + (in - start - 1) % 4;
			}
		}
		else if (*in >= '0' && *in <= '9')
		{
			*in += 4;
		}
		else if (*in >= 'a' && *in <= 'z')
		{
			*in -= 'G';
		}
		else if (*in >= 'A' && *in <= 'Z')
		{
			*in -= 'A';
		}
		else if (*in == '[')
		{
			*in = 0x3e;
		}
		else if (*in == ']')
		{
			*in = 0x3f;
		}
	}
	if (decoded == -1)
	{
		decoded = (in - start) / 4 * 3;
	}
	in = start;
	if (length > 0)
	{
		int count = length;
		int remaining = length;
		do
		{
			QuartToTrip(in, out, count);
			in += 4;
			out += 3;
			remaining -= 4;
			count = remaining;
		} while (remaining > 0);
	}
	if (out_length != NULL)
	{
		*out_length = decoded;
	}
}

void GSFunctions::Encode(const char* in, char* out, int length)
{
	char* start = out;
	for (int i = 0; i < length; i += 3)
	{
		TripToQuart(in, out, length >= 3 ? 3 : length);
		out += 4;
		in += 3;
	}
	char* padding = out;
	if (length % 3 == 1)
	{
		padding = out - 2;
	}
	else if (length % 3 == 2)
	{
		padding = out - 1;
	}
	*out = '\0';
	while (out > start)
	{
		out--;
		if (out >= padding)
		{
			*out = '_';
		}
		else if (*out <= 25)
		{
			*out += 'A';
		}
		else if (*out <= 51)
		{
			*out += 'G';
		}
		else if (*out <= 61)
		{
			*out -= 4;
		}
		else if (*out == 0x3e)
		{
			*out = '[';
		}
		else if (*out == 0x3f)
		{
			*out = ']';
		}
	}
}

bool32_t GSFunctions::IsEncodedString(const char* text)
{
	if (text[0] == '[' && text[1] == '^' && text[2] == ']')
	{
		return true;
	}
	return false;
}

bool32_t GSFunctions::NeedsEncoding(wchar_t* text)
{
	for (; *text != L'\0'; text++)
	{
		if (((char*)text)[1] != '\0')
		{
			return true;
		}
	}
	return false;
}

wchar_t* GSFunctions::DecodeUnicode(const char* text)
{
	static int     current;
	static wchar_t decoded[2][0x200];
	int            length;
	char           buffer[0x55a];
	current ^= 1;
	strncpy(buffer, text, sizeof(buffer) - 1);
	Decode(buffer + 3, (char*)decoded[current], &length);
	decoded[current][length / 2] = L'\0';
	return decoded[current];
}

char* GSFunctions::EncodeUnicode(wchar_t* text)
{
	static int  current;
	static char encoded[2][0x559];
	current ^= 1;
	if (wcslen(text) * 2 > 0x400)
	{
		text[0x200] = L'\0';
	}
	strcpy(encoded[current], "[^]");
	Encode((char*)text, encoded[current] + 3, wcslen(text) * 2);
	return encoded[current];
}
