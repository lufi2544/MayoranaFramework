//

TEST_SUITE_BEGIN("string");

TEST_CASE("Create String, Empty")
{	
	SCRATCH();
	
	string_t string = STRING(temp_arena);
    
	CHECK_NE(string.buffer.data, nullptr);
	CHECK_EQ(string.buffer.size, DEFAULT_EMPTY_STRING_LEN + 1);
	
}

TEST_CASE("Create String, Literal")
{	
	SCRATCH();
	
	const char *Mayorana = "Mayorana";
	u32 Mayorana_size = cstr_size(Mayorana);
	string_t string = STRING_V(temp_arena, Mayorana);	
	
	CHECK_EQ(string, Mayorana);
	CHECK_EQ(string.size, Mayorana_size);
	CHECK_EQ(string.buffer.size, Mayorana_size + 1);
	
}

TEST_CASE("Create String, Literal + Ready to be expanded")
{	
	// TODO IMPLEMENT
}


TEST_CASE("String, Deep Copy")
{
	SCRATCH();
	
	string_t s = STRING_V(temp_arena, "Hello");
	string_t a = string_copy_deep(temp_arena, &s);
	
	u8* buff = (u8*)a.buffer.data;
	buff[0] = 'J';
	
	CHECK_NE(s, a);
	CHECK(s == "Hello"); // the original is not touched
	CHECK(a == "Jello");
	CHECK_EQ(a.size, s.size);
	
}


TEST_CASE("String, contains")
{
	SCRATCH();
	
	string_t s = STRING_V(temp_arena, "aab crate.png");
	CHECK(s.contains("aab"));
	CHECK(s.contains("ab"));  // starts inside a partial match
	CHECK(s.contains("png")); // at the end
	CHECK(s.contains("aab crate.png"));
	CHECK_FALSE(s.contains("crab"));
	CHECK_FALSE(s.contains("pngs"));
	CHECK_FALSE(s.contains("aab crate.png "));
	CHECK_FALSE(s.contains(""));
}


TEST_CASE("String, format")
{
    SCRATCH();
    
    string_t s = STRING_C(temp_arena, "worker%i", 10);
    string_t o = STRING_V(temp_arena, "worker10");
    
    CHECK_EQ(s, o);
}


TEST_CASE("String, format longer than the format text")
{
    SCRATCH();

    string_t s = STRING_C(temp_arena, "%s", "much longer than the two chars of the format");
    CHECK(s == "much longer than the two chars of the format");
}


TEST_CASE("cstr size test")
{
	char name[] = "Juanes";
	bool b = cstr_size(name) == 6;
	
	CHECK_EQ(b, true);
}

TEST_SUITE_END();