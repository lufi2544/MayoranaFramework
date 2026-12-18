
TEST_SUITE_BEGIN("file");

#define TESTS_FILE_PATH (char*)"mayorana_tests.tmp"

// The framework only reads files: the test writes its own with the system.
global_f void
tests_write_file(char *path, char *content, u32 size)
{
#ifdef _WINDOWS
	HANDLE file = CreateFileA(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
	REQUIRE(file != INVALID_HANDLE_VALUE);
	DWORD written = 0;
	WriteFile(file, content, size, &written, 0);
	CloseHandle(file);
#else
	int file = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	REQUIRE(file >= 0);
	REQUIRE(write(file, content, size) == (ssize_t)size);
	close(file);
#endif // _WINDOWS
}

global_f void
tests_delete_file(char *path)
{
#ifdef _WINDOWS
	CHECK(DeleteFileA(path)); // fails if it was left open
#else
	CHECK(unlink(path) == 0);
#endif // _WINDOWS
}

TEST_CASE("read_file_and_add_null_at_end, the text with \\n line ends and closed afterwards")
{
	SCRATCH();
	char content[] = "one\r\ntwo\nthree\r";
	tests_write_file(TESTS_FILE_PATH, content, sizeof(content) - 1);

	buffer_t buffer = read_file_and_add_null_at_end(temp_arena, TESTS_FILE_PATH);
	REQUIRE(buffer.data != nullptr);
	CHECK(cstr_compare((char*)buffer.data, (char*)"one\ntwo\nthree\r"));
	CHECK_EQ(buffer.size, cstr_size((char*)buffer.data) + 1);
	tests_delete_file(TESTS_FILE_PATH);
}

TEST_CASE("read_file_and_add_null_at_end, an empty file is only the 0")
{
	SCRATCH();
	tests_write_file(TESTS_FILE_PATH, (char*)"", 0);
	buffer_t buffer = read_file_and_add_null_at_end(temp_arena, TESTS_FILE_PATH);
	REQUIRE(buffer.data != nullptr);
	CHECK_EQ(buffer.size, 1);
	CHECK_EQ(buffer.data[0], 0);
	tests_delete_file(TESTS_FILE_PATH);
}

TEST_CASE("read_file_and_add_null_at_end, missing or too big: nothing, and the arena as it was")
{
	SCRATCH();
	u64 used = temp_arena->used;
	buffer_t buffer = read_file_and_add_null_at_end(temp_arena, (char*)"does_not_exist.tmp");
	CHECK(buffer.data == nullptr);
	CHECK_EQ(buffer.size, 0);
	CHECK_EQ(temp_arena->used, used);

	tests_write_file(TESTS_FILE_PATH, (char*)"0123456789", 10);
	arena_t arena = push_arena(temp_arena, 10); // not enough for the 0
	buffer = read_file_and_add_null_at_end(&arena, TESTS_FILE_PATH);
	CHECK(buffer.data == nullptr);
	CHECK_EQ(arena.used, 0);
	tests_delete_file(TESTS_FILE_PATH);
}

TEST_SUITE_END();
