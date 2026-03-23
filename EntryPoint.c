#include "Platform.h"
#include "Memory.h"
#include "String.h"
#include "File.h"
#include "MapString.h"
#include "Random.h"
#include "Console.h"
#include "Convert.h"
#include "ConsoleConvertGlue.h"
#include "Debug.h"

typedef struct
{
	U8 random_number;
	U8 guessed_number;
	U8 nearest_mine_distance;
	U8 bet;
	U8 score;
	U1 is_correct;
} GuessResult;

typedef struct
{
	XOShiro256State random_state;
	GuessResult guess_results[U1_MAX];
	U1 guess_results_size;
	U8 score;
} GameState;

#define MAX_MINES 8
typedef struct
{
	U1 random_number;
	U1 random_mines_count;
	U1 random_mines[MAX_MINES];
} RoundState;

typedef struct
{
	U1 round_number;
	U1 number_start;
	U1 number_end;
	U1 number_mines;
	S1 move_amount;
	StringView entry_message_key;
} RoundSettings;


#define INVALID_NUMBER 255
#define U8_ROUND_SCORE 10

U8 GetRandomNumberInRange(GameState* game_state, U8 min, U8 max)
{
	return (RandomXOShiro256Generate(&game_state->random_state) % (max - min + 1)) + min;
}

void RandomizeArray(GameState* game_state, U1* in_array, U1 array_count)
{
	if (array_count)
	{
		for (U1 i = 0; i < array_count - 1; ++i)
		{
			U1 swap_with_index = GetRandomNumberInRange(game_state, i, array_count - 1);
			if (i == swap_with_index) continue;
			U1 swap_temp = in_array[swap_with_index];
			in_array[swap_with_index] = in_array[i];
			in_array[i] = swap_temp;
		}
	}
}

U1 ArrayContains(U1* in_array, U1 array_count, U1 value)
{
	for (U1 i = 0; i < array_count; ++i)
	{
		if (in_array[i] == value) return 1;
	}
	return 0;
}

void GenerateRoundState(GameState* game_state, RoundState* round_state, RoundSettings* round_settings, U8 number_guessed)
{
	DEBUG_RUNTIME_ASSERT(round_settings->number_mines < MAX_MINES, "Expected: mines cannot execeed MAX_MINES");
	DEBUG_RUNTIME_ASSERT(round_settings->number_end - round_settings->number_start > round_settings->number_mines, "Expected: mines cant fit the provided range");

	const U8 shifted_number_end = round_settings->number_end + (number_guessed != INVALID_NUMBER);
	round_state->random_number = GetRandomNumberInRange(game_state, round_settings->number_start, shifted_number_end);
	round_state->random_number += (round_state->random_number >= number_guessed);
	round_state->random_mines_count = round_settings->number_mines;

	U1 spots_count = 0;
	for (U8 i = round_settings->number_start; i <= round_settings->number_end && i < MAX_MINES; ++i)
	{
		//skip the random number
		if (i == round_state->random_number) continue;
		if (i == number_guessed) continue;
		round_state->random_mines[spots_count++] = i;
	}

	RandomizeArray(game_state, round_state->random_mines, spots_count);
}

void AddStat(GameState* game_state, RoundState* round_state, U8 guessed_number, U8 bet)
{
	U1 guessed = (round_state->random_number == guessed_number);

	// Get nearest mine
	U1 nearest_distance = U1_MAX;
	for (U1 i = 0; i < round_state->random_mines_count; ++i)
	{
		U1 distance = (round_state->random_mines[i] > guessed_number) ? round_state->random_mines[i] - guessed_number : guessed_number - round_state->random_mines[i];
		nearest_distance = (nearest_distance < distance)? nearest_distance : distance;
	}

	// Add score
	game_state->guess_results[game_state->guess_results_size++] = (GuessResult){
		.random_number = round_state->random_number,
		.guessed_number = guessed_number,
		.nearest_mine_distance = nearest_distance,
		.bet = bet,
		.score = game_state->score,
		.is_correct = guessed
	};
}

enum EStatType : U1
{
	EStatType_Number = (1u << 1),
	EStatType_Mine = (1u << 2),
	EStatType_Points = (1u << 3),
};

void DisplayStats(GameState* game_state, enum EStatType stat_types)
{
	// Display Stats
	ConsoleLogStringView(StringViewCreate("\nGuess"));
	if (stat_types & EStatType_Number)
	{
		ConsoleLogStringView(StringViewCreate("\tNumber"));
	}
	ConsoleLogStringView(StringViewCreate("\tResult"));
	if (stat_types & EStatType_Mine)
	{
		ConsoleLogStringView(StringViewCreate("\tDanger"));
	}
	if (stat_types & EStatType_Points)
	{
		ConsoleLogStringView(StringViewCreate("\tPoints"));
	}
	ConsoleLogStringView(StringViewCreate("\n"));
	for (U1 i = 0; i < game_state->guess_results_size; ++i)
	{
		char buffer[U8_MAX_STRING_SIZE];
		ConsoleLogStringView(StringViewU8(game_state->guess_results[i].guessed_number, buffer, U8_MAX_STRING_SIZE));
		if(stat_types & EStatType_Number)
		{
			ConsoleLogStringView(StringViewCreate("\t"));
			ConsoleLogStringView(StringViewU8(game_state->guess_results[i].random_number, buffer, U8_MAX_STRING_SIZE));
		}
		ConsoleLogStringView(StringViewCreate("\t"));
		ConsoleLogStringView(StringViewCreate((game_state->guess_results[i].is_correct == 1) ? "\3" : "x"));
		if (stat_types & EStatType_Mine)
		{
			ConsoleLogStringView(StringViewCreate("\t"));
			ConsoleLogStringView(StringViewU8(game_state->guess_results[i].nearest_mine_distance, buffer, U8_MAX_STRING_SIZE));
		}
		if (stat_types & EStatType_Points)
		{
			ConsoleLogStringView(StringViewCreate("\t"));
			ConsoleLogStringView(StringViewU8(game_state->guess_results[i].score, buffer, U8_MAX_STRING_SIZE));
			if (game_state->guess_results[i].bet)
			{
				ConsoleLogStringView(StringViewCreate(" ("));
				ConsoleLogStringView(StringViewCreate((game_state->guess_results[i].is_correct == 1) ? "+" : "-"));
				ConsoleLogStringView(StringViewU8(game_state->guess_results[i].bet, buffer, U8_MAX_STRING_SIZE));
				ConsoleLogStringView(StringViewCreate(")"));
			}
		}
		ConsoleLogStringView(StringViewCreate("\n"));
	}

	ConsoleLogStringView(StringViewCreate("\n"));
}

U1 PlayRound1(GameState* game_state, RoundSettings* round_settings, MapString* dialog_map)
{
	// ROUND 1: 1 to 5, 1 Mine, keep guessing until correct or hit mine

	const U1 number_start = 1;
	const U1 number_end = 5;

	U8 random_number = GetRandomNumberInRange(game_state, number_start, number_end);
	U8 random_mine_offset = GetRandomNumberInRange(game_state, 0, number_end - number_start);
	U8 offseted_mine = random_number + random_mine_offset;
	U8 random_mine = (offseted_mine > number_end) ? offseted_mine - number_end : offseted_mine;

	game_state->guess_results_size = 0;
	U8 guessed_number = 0;

	//Setup input buffer
	const U4 input_capacity = U8_MAX_STRING_SIZE;
	Char input_buffer[input_capacity];
	U4 input_size = 0;

	// Entry Message
	ConsoleLogStringView(StringViewCreate("---------------------------------------\n"));
	ConsoleLogStringView(StringViewCreate("Trial Grounds 1\n"));
	ConsoleLogStringView(StringViewCreate("---------------------------------------\n\n"));
	StringView dialog_string;
	MapGet(dialog_map, StringViewCreate("round_1_welcome"), &dialog_string);
	ConsoleLogStringView(dialog_string);

	// Read First Guess
	ConsoleLogStringView(StringViewCreate("\n\nEnter your guess (1 - 5)\n> "));
	input_size = ConsoleRead(input_buffer, input_capacity);
	guessed_number = ConvertU8(input_buffer, input_size);

	// Adjust for early guess
	if (guessed_number == random_number || guessed_number == random_mine)
	{
		// Get a random number to offset from guessed number
		U8 random_number_to_shift = GetRandomNumberInRange(game_state, 1, number_end - number_start);
		U8 offseted_number = guessed_number + random_number_to_shift;
		random_number = (offseted_number > number_end)? offseted_number - number_end : offseted_number;

		// There are only 3 possible places. 1 is taken by the guessed and other by the mine
		U8 random_mine_to_shift = GetRandomNumberInRange(game_state, 1, number_end - number_start - 1);
		// we shift the range by 1 when we go passed the mine
		random_mine_to_shift += (random_mine_to_shift >= random_number_to_shift);
		U8 offseted_mine = guessed_number + random_mine_to_shift;
		random_mine = (offseted_mine > number_end) ? offseted_mine - number_end : offseted_mine;
	}

	//Store first guess result
	game_state->guess_results[game_state->guess_results_size++] = (GuessResult){
		.guessed_number = guessed_number,
		.nearest_mine_distance = (random_mine > guessed_number) ? random_mine - guessed_number : guessed_number - random_mine ,
		.bet = 0,
		.is_correct = 0
	};

	// First Guess Acknowlege
	ConsoleClear();
	ConsoleLogStringView(StringViewCreate("---------------------------------------\n"));
	ConsoleLogStringView(StringViewCreate("Trial Grounds 1\n"));
	ConsoleLogStringView(StringViewCreate("---------------------------------------\n\n"));
	StringView dialog_string_2;
	MapGet(dialog_map, StringViewCreate("round_1_first_guess"), &dialog_string_2);
	ConsoleLogStringView(dialog_string_2);
	ConsoleLogStringView(StringViewCreate("\n\n"));

	DisplayStats(game_state, EStatType_Mine);

guess_loop:

	// Read Second Guess
	ConsoleLogStringView(StringViewCreate("\nEnter your guess (1 - 5)\n> "));
	input_size = ConsoleRead(input_buffer, input_capacity);
	guessed_number = ConvertU8(input_buffer, input_size);

	// Handle Second Guess
	if (guessed_number == random_number)
	{
		ConsoleClear();

		ConsoleLogStringView(StringViewCreate("---------------------------------------\n"));
		ConsoleLogStringView(StringViewCreate("Trial Grounds 1\n"));
		ConsoleLogStringView(StringViewCreate("---------------------------------------\n\n"));

		// Store correct guess
		game_state->guess_results[game_state->guess_results_size++] = (GuessResult){
			.guessed_number = guessed_number,
			.nearest_mine_distance = (random_mine > guessed_number) ? random_mine - guessed_number : guessed_number - random_mine,
			.bet = 0,
			.is_correct = 1
		};

		// Display Stats
		DisplayStats(game_state, EStatType_Mine);

		// Display Points
		game_state->score += U8_ROUND_SCORE;
		ConsoleLogStringView(StringViewCreate("\nPoints: "));
		ConsoleLogU8(game_state->score);
		ConsoleLogStringView(StringViewCreate("\n\n"));

		//Display success message
		StringView dialog_success;
		MapGet(dialog_map, StringViewCreate("round_1_success"), &dialog_success);
		ConsoleLogStringView(dialog_success);
		ConsoleLogStringView(StringViewCreate("\n\nPress enter to continue.\n"));

		// Read input to continue
		input_size = ConsoleRead(input_buffer, input_capacity);

		ConsoleClear();

		return 1;
	}
	else if (guessed_number == random_mine)
	{
		ConsoleClear();

		ConsoleLogStringView(StringViewCreate("---------------------------------------\n"));
		ConsoleLogStringView(StringViewCreate("Trial Grounds 1\n"));
		ConsoleLogStringView(StringViewCreate("---------------------------------------\n\n"));

		// Add Fail score
		game_state->guess_results[game_state->guess_results_size++] = (GuessResult){
			.guessed_number = guessed_number,
			.nearest_mine_distance = (random_mine > guessed_number) ? random_mine - guessed_number : guessed_number - random_mine ,
			.bet = 0,
			.is_correct = 0
		};

		// Display Stats
		DisplayStats(game_state, EStatType_Mine);

		// Display Result
		StringView dialog_fail;
		MapGet(dialog_map, StringViewCreate("round_fail"), &dialog_fail);
		ConsoleLogStringView(dialog_fail);
		ConsoleLogStringView(StringViewCreate("\n"));

		// Read input to continue
		input_size = ConsoleRead(input_buffer, input_capacity);

		ConsoleClear();

		return 0;
	}
	else
	{
		ConsoleClear();

		ConsoleLogStringView(StringViewCreate("---------------------------------------\n"));
		ConsoleLogStringView(StringViewCreate("Trial Grounds 1\n"));
		ConsoleLogStringView(StringViewCreate("---------------------------------------\n\n"));

		game_state->guess_results[game_state->guess_results_size++] = (GuessResult){
			.guessed_number = guessed_number,
			.nearest_mine_distance = (random_mine > guessed_number) ? random_mine - guessed_number : guessed_number - random_mine ,
			.bet = 0,
			.is_correct = 0
		};

		DisplayStats(game_state, EStatType_Mine);

		char buffer[] = "round_continue_1";
		StringView dialog_key = StringViewCreate(buffer);
		buffer[dialog_key.size - 1] = '0' + GetRandomNumberInRange(game_state, 1, 7);
		StringView dialog_continue;
		MapGet(dialog_map, dialog_key, &dialog_continue);
		ConsoleLogStringView(dialog_continue);
		ConsoleLogStringView(StringViewCreate("\n"));

		goto guess_loop;
	}

}

U1 PlayRound(GameState* game_state, RoundSettings* round_settings, MapString* dialog_map)
{
	ConsoleClear();

	RoundState round_state;
	GenerateRoundState(game_state, &round_state, round_settings, INVALID_NUMBER);

	game_state->guess_results_size = 0;
	U8 guessed_number = 0;
	U8 bet_amount = 0;
	U1 first_mine_hit = 1;

	//Setup input buffer
	const U4 input_capacity = U8_MAX_STRING_SIZE;
	Char input_buffer[input_capacity];
	U4 input_size = 0;

	// Entry Message
	ConsoleLogStringView(StringViewCreate("---------------------------------------\n"));
	ConsoleLogStringView(StringViewCreate("Trial Grounds "));
	ConsoleLogU8(round_settings->round_number);
	ConsoleLogStringView(StringViewCreate("\n---------------------------------------\n\n"));

	StringView dialog_string;
	MapGet(dialog_map, round_settings->entry_message_key, &dialog_string);
	ConsoleLogStringView(dialog_string);

guess_loop:

	// Read Second Guess
	ConsoleLogStringView(StringViewCreate("\n\nChoose your number (1-"));
	ConsoleLogU8(round_settings->number_end);
	ConsoleLogStringView(StringViewCreate(")"));
	ConsoleLogStringView(StringViewCreate("\n> "));
	input_size = ConsoleRead(input_buffer, input_capacity);
	guessed_number = ConvertU8(input_buffer, input_size);

	// Read the bet
	if (game_state->score > 0)
	{
		ConsoleLogStringView(StringViewCreate("\nYou have "));
		ConsoleLogU8(game_state->score);
		ConsoleLogStringView(StringViewCreate(" points."));
	}

	if (game_state->score > 0)
	{
		ConsoleLogStringView(StringViewCreate("\nPlace your wager (or 0 to skip)"));
		ConsoleLogStringView(StringViewCreate("\n> "));
		input_size = ConsoleRead(input_buffer, input_capacity);
		bet_amount = ConvertU8(input_buffer, input_size);
		if(bet_amount > game_state->score)
		{
			bet_amount = game_state->score;
		}
	}
	else
	{
		bet_amount = 0;
	}

	// Handle Second Guess
	if (guessed_number == round_state.random_number)
	{
		ConsoleClear();

		ConsoleLogStringView(StringViewCreate("---------------------------------------\n"));
		ConsoleLogStringView(StringViewCreate("Trial Grounds "));
		ConsoleLogU8(round_settings->round_number);
		ConsoleLogStringView(StringViewCreate("\n---------------------------------------\n\n"));

		game_state->score += bet_amount;
		AddStat(game_state, &round_state, guessed_number, bet_amount);

		enum EStatType stat_type = EStatType_Number | EStatType_Points;
		if (round_settings->number_mines)
		{
			stat_type |= EStatType_Mine;
		}
		DisplayStats(game_state, stat_type);

		game_state->score += U8_ROUND_SCORE;

		// Display Result
		ConsoleLogStringView(StringViewCreate("Correct!\n+10 points.\n\n"));
		StringView dialog_string;
		if (bet_amount)
		{
			MapGet(dialog_map, StringViewCreate("round_2_success_bet"), &dialog_string);
			ConsoleLogStringView(dialog_string);
			ConsoleLogStringView(StringViewCreate("\n+"));
			ConsoleLogU8(bet_amount);
			ConsoleLogStringView(StringViewCreate(" points.\n"));
		}
		else
		{
			MapGet(dialog_map, StringViewCreate("round_2_success"), &dialog_string);
			ConsoleLogStringView(dialog_string);
		}

		// Total Points
		ConsoleLogStringView(StringViewCreate("\nYou now hold "));
		ConsoleLogU8(game_state->score);
		ConsoleLogStringView(StringViewCreate(" points.\n"));
		ConsoleLogStringView(StringViewCreate("\nPress enter to continue!\n"));

		// Read input to continue
		input_size = ConsoleRead(input_buffer, input_capacity);

		return 1;
	}
	else if (ArrayContains(round_state.random_mines, round_state.random_mines_count, guessed_number))
	{
		ConsoleClear();

		ConsoleLogStringView(StringViewCreate("---------------------------------------\n"));
		ConsoleLogStringView(StringViewCreate("Trial Grounds "));
		ConsoleLogU8(round_settings->round_number);
		ConsoleLogStringView(StringViewCreate("\n---------------------------------------\n\n"));

		// Adjust for early guess
		if (first_mine_hit)
		{
			GenerateRoundState(game_state, &round_state, round_settings, guessed_number);
		}

		game_state->score -= bet_amount;
		AddStat(game_state, &round_state, guessed_number, bet_amount);

		if (first_mine_hit)
		{
			DisplayStats(game_state, EStatType_Mine | EStatType_Points);
		}
		else
		{
			DisplayStats(game_state, EStatType_Number | EStatType_Mine | EStatType_Points);
		}

		if (first_mine_hit)
		{
			first_mine_hit = 0;

			// Move the random number
			round_state.random_number += round_settings->move_amount;
			if (round_state.random_number > round_settings->number_end)
				round_state.random_number = round_settings->number_start + (round_state.random_number - round_settings->number_end - 1);
			else if (round_state.random_number < round_settings->number_start)
				round_state.random_number = round_settings->number_end - (round_settings->number_start - round_state.random_number - 1);

			goto guess_loop;
		}

		// Display Result
		StringView dialog_string;
		MapGet(dialog_map, StringViewCreate("round_2_fail"), &dialog_string);
		ConsoleLogStringView(dialog_string);
		ConsoleLogStringView(StringViewCreate("\n"));

		if (bet_amount)
		{
			ConsoleLogStringView(StringViewCreate("\n"));
			MapGet(dialog_map, StringViewCreate("round_bet_lost"), &dialog_string);
			ConsoleLogStringView(dialog_string);

			ConsoleLogStringView(StringViewCreate("\n-"));
			ConsoleLogU8(bet_amount);
			ConsoleLogStringView(StringViewCreate(" points.\n"));

			// Total Points
			ConsoleLogStringView(StringViewCreate("\nYou now hold "));
			ConsoleLogU8(game_state->score);
			ConsoleLogStringView(StringViewCreate(" points.\n"));
		}

		ConsoleLogStringView(StringViewCreate("\nThe trial continues.\n"));

		// Read input to continue
		input_size = ConsoleRead(input_buffer, input_capacity);

		return 0;
	}
	else
	{
		ConsoleClear();

		ConsoleLogStringView(StringViewCreate("---------------------------------------\n"));
		ConsoleLogStringView(StringViewCreate("Trial Grounds "));
		ConsoleLogU8(round_settings->round_number);
		ConsoleLogStringView(StringViewCreate("\n---------------------------------------\n\n"));

		game_state->score -= bet_amount;

		AddStat(game_state, &round_state, guessed_number, bet_amount);

		enum EStatType stat_type = EStatType_Points;
		if (round_settings->number_mines)
		{
			stat_type |= EStatType_Mine;
		}
		DisplayStats(game_state, stat_type);

		first_mine_hit = 0;

		// Move the random number
		round_state.random_number += round_settings->move_amount;
		if (round_state.random_number > round_settings->number_end)
			round_state.random_number = round_settings->number_start + (round_state.random_number - round_settings->number_end - 1);
		else if (round_state.random_number < round_settings->number_start)
			round_state.random_number = round_settings->number_end - (round_settings->number_start - round_state.random_number - 1);

		char buffer[] = "round_continue_1";
		StringView dialog_key = StringViewCreate(buffer);
		buffer[dialog_key.size - 1] = '0' + GetRandomNumberInRange(game_state, 1, 7);
		StringView dialog_continue;
		MapGet(dialog_map, dialog_key, &dialog_continue);
		ConsoleLogStringView(dialog_continue);
		ConsoleLogStringView(StringViewCreate("\n"));

		goto guess_loop;
	}

}

void StringTrim(StringView* string)
{
	//Trim Start
	for (U4 i = 0; i < string->size; ++i)
	{
		if ( string->buffer[i] == '\n' 
			|| string->buffer[i] == '\r'
			|| string->buffer[i] == ' '
			)
		{
			string->buffer++;
			--i;
			--string->size;
		}
		else
		{
			break;
		}
	}

	//Trim End
	for (U4 i = string->size - 1; i > 0; --i)
	{
		if (string->buffer[i] == '\n'
			|| string->buffer[i] == '\r'
			|| string->buffer[i] == ' '
			)
		{
			--string->size;
		}
		else
		{
			break;
		}
	}
}

void LoadMapFromFile(MapString* dialog_map, Char* file_buffer, U8 buffer_size)
{
	// Read file
	FileReadHandle file_read_handle = FileOpenForRead("dialog.txt");
	U4 bytes_read = 0;
	FileRead(file_read_handle, file_buffer, buffer_size, &bytes_read);
	FileClose(file_read_handle);

	// Get string value pairs
	U1 state = 0; // 0 = init, 1 = ready to read
	for (U4 buffer_index = 0; buffer_index < bytes_read; ++buffer_index)
	{
		if (state == 0)
		{
			while (file_buffer[buffer_index] != '#')
			{
				++buffer_index;
			}
			state = 1;
		}

		// read key
		StringView key;
		if (file_buffer[buffer_index] == '#')
		{
			key.size = 0;
			key.buffer = file_buffer + buffer_index + 1;
			while (file_buffer[buffer_index] != '\n' && buffer_index < bytes_read)
			{
				key.size++;
				buffer_index++;
			}
		}

		//read value
		StringView value;
		value.size = 0;
		value.buffer = file_buffer + buffer_index + 1;
		while (file_buffer[buffer_index] != '#' && buffer_index < bytes_read)
		{
			value.size++;
			buffer_index++;
		}
		value.size--;
		buffer_index--;

		StringTrim(&key);
		StringTrim(&value);
		MapAdd(dialog_map, key, value);
	}
}

void Startup(U4 argc, Char** argv)
{
	// Setup

	Arena arena = ArenaCreate(1024 * 1024); // 1 MB arena

	const U4 buffer_size = 4096u;
	Char file_buffer[buffer_size];

	//Map
	MapString dialog_map = {
		.keys = {},
		.values = {},
		.size = 0,
	};

	LoadMapFromFile(&dialog_map, file_buffer, buffer_size);

	// --------------------------------------------------------------------
		
	GameState game_state = (GameState) {
		.random_state = RandomXOShiro256StateCreate(__builtin_ia32_rdtsc()),
		.guess_results = {},
		.guess_results_size = 0,
		.score = 0
	};


	// --------------------------------------------------------------------

	RoundSettings round_settings[] = {
		{
			.round_number = 1,
			.number_start = 1,
			.number_end = 5,
			.number_mines = 1,
			.move_amount = 0,
			.entry_message_key = StringViewCreate("round_1_welcome")
		},
		{
			.round_number = 2,
			.number_start = 1,
			.number_end = 6,
			.number_mines = 2,
			.move_amount = 0,
			.entry_message_key = StringViewCreate("round_2_intro")
		},
		{
			.round_number = 3,
			.number_start = 1,
			.number_end = 7,
			.number_mines = 0,
			.move_amount = 1,
			.entry_message_key = StringViewCreate("round_3_intro")
		},
		{
			.round_number = 4,
			.number_start = 1,
			.number_end = 8,
			.number_mines = 1,
			.move_amount = -1,
			.entry_message_key = StringViewCreate("round_4_intro")
		},
		{
			.round_number = 5,
			.number_start = 1,
			.number_end = 9,
			.number_mines = 1,
			.move_amount = 7,
			.entry_message_key = StringViewCreate("round_5_intro")
		},
		{
			.round_number = 6,
			.number_start = 1,
			.number_end = 10,
			.number_mines = 0,
			.move_amount = GetRandomNumberInRange(&game_state, 1, 3),
			.entry_message_key = StringViewCreate("round_6_intro")
		},
		{
			.round_number = 7,
			.number_start = 1,
			.number_end = 10,
			.number_mines = 3,
			.move_amount = GetRandomNumberInRange(&game_state, 1, 3),
			.entry_message_key = StringViewCreate("round_7_intro")
		}
	};

	//Round 1
	while (PlayRound1(&game_state, &round_settings[0], &dialog_map) == 0);

	//Round 2
	while (PlayRound(&game_state, &round_settings[1], &dialog_map) == 0);

	//Round 3
	while(PlayRound(&game_state, &round_settings[2], &dialog_map) == 0);

	//Round 4
	while(PlayRound(&game_state, &round_settings[3], &dialog_map) == 0);
	
	//Round 5
	while(PlayRound(&game_state, &round_settings[4], &dialog_map) == 0);

	//Round 6
	while(PlayRound(&game_state, &round_settings[5], &dialog_map) == 0);

	//Round 7
	while(PlayRound(&game_state, &round_settings[6], &dialog_map) == 0);

	ConsoleClear();
	ConsoleLogStringView(StringViewCreate("\n\n\n"));

	// Display Ending
	StringView dialog_end;
	MapGet(&dialog_map, StringViewCreate("ending"), &dialog_end);
	ConsoleLogStringView(dialog_end);
	ConsoleLogStringView(StringViewCreate("\n"));
	ConsoleLogStringView(StringViewCreate("\nYour final score: "));
	ConsoleLogU8(game_state.score);

	//High Score
	{
		FileReadHandle file_read_handle = FileOpenForRead("highscore.txt");
		const U4 buffer_size = 8u;
		Char file_buffer[buffer_size];
		U4 bytes_read = 0;
		FileRead(file_read_handle, file_buffer, buffer_size, &bytes_read);
		FileClose(file_read_handle);
		U8 highscore = ConvertU8(file_buffer, bytes_read);
		if (game_state.score > highscore)
		{
			ConsoleLogStringView(StringViewCreate("\nNEW HIGH SCORE!!!"));
			StringView new_highscore_string = StringViewU8(game_state.score, file_buffer, buffer_size);

			FileReadHandle file_write_handle = FileOpenForWrite("highscore.txt");
			FileWrite(file_write_handle, new_highscore_string.buffer, new_highscore_string.size, &bytes_read);
			FileClose(file_write_handle);
		}
		else
		{
			ConsoleLogStringView(StringViewCreate("\n\nHighest score: "));
			ConsoleLogU8(highscore);
		}
	}

	// Read input to continue
	ConsoleLogStringView(StringViewCreate("\n\n\nPress enter to exit!\n"));
	const U4 input_capacity = U8_MAX_STRING_SIZE;
	Char input_buffer[input_capacity];
	ConsoleRead(input_buffer, input_capacity);

}