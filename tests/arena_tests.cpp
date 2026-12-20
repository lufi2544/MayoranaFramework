//

struct arena_test_struct_t
{
	u32 a;
	f32 b;
	u8 bytes[37];
};

// Leaves garbage where the next push of the scratch will land, as a reused arena does.
internal_f void
ArenaTestsDirty(arena_t *arena, u64 size)
{
	SCRATCH_ARENA(arena);
	u8 *bytes = (u8*)push_size(temp_arena, size);
	for(u64 idx = 0;
		idx < size;
		++idx)
	{
		bytes[idx] = 0xCD;
	}
}

TEST_SUITE_BEGIN("arena");

TEST_CASE("push_struct_zeroed gives a struct at zero, even over memory used before")
{
	SCRATCH();
	ArenaTestsDirty(temp_arena, sizeof(arena_test_struct_t));

	u64 used_before = temp_arena->used;
	arena_test_struct_t *test = push_struct_zeroed(temp_arena, arena_test_struct_t);

	CHECK_EQ(temp_arena->used - used_before, sizeof(arena_test_struct_t));
	CHECK_EQ(test->a, 0u);
	CHECK_EQ(test->b, 0.0f);
	for(u32 idx = 0;
		idx < ArrayCount(test->bytes);
		++idx)
	{
		CHECK_EQ(test->bytes[idx], 0);
	}
}

TEST_CASE("push_array_zeroed and push_size_zeroed clear every byte, and nothing after them")
{
	SCRATCH();
	u32 count = 100;
	u64 array_size = count * sizeof(arena_test_struct_t);
	ArenaTestsDirty(temp_arena, array_size + 64);

	arena_test_struct_t *array = push_array_zeroed(temp_arena, count, arena_test_struct_t);
	u8 *array_bytes = (u8*)array;
	u32 non_zero_count = 0;
	for(u64 idx = 0;
		idx < array_size;
		++idx)
	{
		if(array_bytes[idx] != 0)
		{
			++non_zero_count;
		}
	}
	CHECK_EQ(non_zero_count, 0u);

	u8 *bytes = (u8*)push_size_zeroed(temp_arena, 31);
	for(u32 idx = 0;
		idx < 31;
		++idx)
	{
		CHECK_EQ(bytes[idx], 0);
	}

	// What comes after is not touched.
	u8 *after = (u8*)push_size(temp_arena, 1);
	CHECK_EQ(after[0], 0xCD);
}

TEST_CASE("push_size_zeroed of 0 bytes takes nothing")
{
	SCRATCH();
	u64 used_before = temp_arena->used;
	push_size_zeroed(temp_arena, 0);
	CHECK_EQ(temp_arena->used, used_before);
}

TEST_SUITE_END();
