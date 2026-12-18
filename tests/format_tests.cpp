/* text_format: the expected texts are printf's. */

TEST_SUITE_BEGIN("format");

global_f bool
tests_format_is(char *expected, char *format, ...)
{
	char text[512];
	va_list args;
	va_start(args, format);
	u32 length = text_format_args(text, sizeof(text), format, args);
	va_end(args);

	bool b_result = (length == cstr_size(text)) && cstr_compare(text, expected);
	if(!b_result)
	{
		console_print((char*)"expected [%s], got [%s]\n", expected, text);
	}
	return b_result;
}

#define CHECK_FORMAT(expected, format, ...)                                                  \
{                                                                                            \
bool b_same = tests_format_is((char*)expected, (char*)format, ##__VA_ARGS__);                \
CHECK(b_same);                                                                               \
}

TEST_CASE("text_format, texts")
{
	CHECK_FORMAT("nothing to fill, 100%", "nothing to fill, 100%%");
	CHECK_FORMAT("one and ", "%s and %s", "one", "");
	CHECK_FORMAT("abc|ab|   ab|ab   |", "%.*s|%.2s|%5s|%-5s|", 3, "abcdef", "abcdef", "ab", "ab");
	CHECK_FORMAT("ab", "%c%c", 'a', 'b');
	CHECK_FORMAT("../data/grid.hlsl", "%ls", L"../data/grid.hlsl");
	CHECK_FORMAT("(null)", "%s", (char*)0);
}

TEST_CASE("text_format, integers")
{
	CHECK_FORMAT("0 4294967295 -2147483648 12", "%u %u %d %i", 0u, 4294967295u, -2147483647 - 1, 12);
	CHECK_FORMAT("4000000000 -5", "%lu %ld", 4000000000ul, -5l);
	CHECK_FORMAT("18446744073709551615 -9223372036854775808", "%llu %lld", 18446744073709551615ull, -9223372036854775807ll - 1);
	CHECK_FORMAT("123456789012", "%zu", (size_t)123456789012ull);
	CHECK_FORMAT("ff ABCD 00001234 000000FF 123456789abc", "%x %X %08lx %08X %llx", 255u, 0xABCDu, 0x1234ul, 0xFFu, 0x123456789ABCull);
	CHECK_FORMAT("   42|42   |00042|-0042", "%5d|%-5d|%05d|%05d", 42, 42, 42, -42);
}

TEST_CASE("text_format, floats")
{
	CHECK_FORMAT("1.235 3 0.100000 -0.1", "%.3f %.0f %f %.1f", 1.23456, 2.6, 0.1, -0.06);
	CHECK_FORMAT("    3.14 1.00 -12.50", "%8.2f %.2f %.2f", 3.14159, 0.995001, -12.5);
	CHECK_FORMAT("1.000 1234567.000", "%.3f %.3f", 0.9996, 1234567.0);
	CHECK_FORMAT("100000000000000000000.0", "%.1f", 1e20);
	f64 zero = 0.0;
	CHECK_FORMAT("inf -inf nan", "%f %f %f", 1.0 / zero, -1.0 / zero, zero / zero);
	char text[16];
	CHECK_EQ(text_format(text, sizeof(text), (char*)"%f", 1.7e308), 15); // the longest: cut, nothing written outside
}

TEST_CASE("text_format, unknown specs and texts that do not fit")
{
	// What follows an unknown one is left as it is: it would read the wrong argument.
	CHECK_FORMAT("1 then %q %u", "%u then %q %u", 1u, 2u);

	char text[8];
	CHECK_EQ(text_format(text, sizeof(text), (char*)"%s", "0123456789"), 7);
	CHECK(cstr_compare(text, (char*)"0123456"));
	CHECK_EQ(text_format(text, sizeof(text), (char*)"abcde%u", 12345u), 7);
	CHECK(cstr_compare(text, (char*)"abcde12"));
	CHECK_EQ(text_format(text, 0, (char*)"a"), 0);
}

TEST_SUITE_END();
