


TEST_SUITE_BEGIN("Multithreading");

TEST_CASE("Move leaves the value behind: the thread changes owner")
{
	SCRATCH();
	mythread_t a;
	u32 value = 0;
	start_thread(&a, temp_arena, STRING_V(temp_arena, "moved"), [](void *data) { *(u32*)data = 20; }, &value);
	mythread_t b = Move(a);
	CHECK(a.handle == 0);
	CHECK(b.handle != 0);
	end_thread(&b, true);
	CHECK_EQ(value, 20);
}

struct tests_lock_t
{
	critical_section_t section;
	u32 counter = 0;
	volatile u32 b_try_result = 2;
};

#define TESTS_LOCK_ROUNDS 20000

TEST_CASE("scoped_lock_t: only one thread at a time")
{
	SCRATCH();
	tests_lock_t shared;
	auto Add = [](void *data)
	{
		tests_lock_t *lock = (tests_lock_t*)data;
		for(u32 idx = 0; idx < TESTS_LOCK_ROUNDS; ++idx)
		{
			scoped_lock_t scoped(&lock->section);
			lock->counter += 1; // not atomic: it loses some if two threads are inside
		}
	};

	mythread_t threads[4];
	for(u32 idx = 0; idx < 4; ++idx)
	{
		start_thread(&threads[idx], temp_arena, STRING_C(temp_arena, "lock%u", idx), Add, &shared);
	}
	for(u32 idx = 0; idx < 4; ++idx)
	{
		end_thread(&threads[idx], true);
	}
	CHECK_EQ(shared.counter, 4 * TESTS_LOCK_ROUNDS);
}

TEST_CASE("scoped_lock_t: taken until the end of its scope, or until unlock")
{
	SCRATCH();
	tests_lock_t shared;
	// From another thread: the one that has the section can always take it again.
	auto Try = [](void *data)
	{
		tests_lock_t *lock = (tests_lock_t*)data;
		lock->b_try_result = lock->section.try_lock() ? 1 : 0;
		if(lock->b_try_result)
		{
			lock->section.unlock();
		}
	};

	mythread_t thread;
	{
		scoped_lock_t scoped(&shared.section);
		CHECK(scoped.bOwnsLock);
		start_thread(&thread, temp_arena, STRING_V(temp_arena, "try"), Try, &shared);
		end_thread(&thread, true);
		CHECK_EQ(shared.b_try_result, 0);

		scoped.unlock();
		CHECK_FALSE(scoped.bOwnsLock);
		start_thread(&thread, temp_arena, STRING_V(temp_arena, "try"), Try, &shared);
		end_thread(&thread, true);
		CHECK_EQ(shared.b_try_result, 1);
	} // does not unlock a second time
	start_thread(&thread, temp_arena, STRING_V(temp_arena, "try"), Try, &shared);
	end_thread(&thread, true);
	CHECK_EQ(shared.b_try_result, 1);
}

TEST_CASE("mythread_t multiple threads")
{
    SCRATCH();
	
    const int count = 4;
    int values[count] = {};
	
    auto ThreadFunc = [](void* data)
    {
        int* ptr = (int*)data;
        *ptr += 10;
    };
	
    mythread_t threads[count];
	
    for (int i = 0; i < count; ++i)
    {
        start_thread(&threads[i],
                     temp_arena,
                     STRING_C(temp_arena, "worker%i", i),
                     ThreadFunc,
                     &values[i]);
    }
	
    for (int i = 0; i < count; ++i)
    {
        end_thread(&threads[i], true);
    }
	
    for (int i = 0; i < count; ++i)
    {
        CHECK_EQ(values[i], 10);
    }
}



//////////////////// JOB MANAGER ///////////////////////////

TEST_CASE("job_manager executes single job")
{
    SCRATCH();
	
    job_manager_t manager;
    manager.init(temp_arena, 1, 16);
	
    static int result = 0;
	
    auto Job = [](void* )
    {
        result = 77;
    };
	
    manager.PushJob(Job, 0);
	
    while (IsJobManagerBusy(&manager))
    {
        thread_sleep(1);
    }
	
    CHECK_EQ(result == 77, true);
	
	JobManagerShutDown(&manager);
}

TEST_CASE("job_manager executes multiple jobs single worker")
{
	
	bJobsActive = true;
    SCRATCH();
	
    job_manager_t manager;
    manager.init(temp_arena, 1, 64);
	
    static volatile u32 counter;
    counter = 0;
	
    auto Job = [](void*)
    {
        MY_InterlockedIncrement(&counter);
    };
	
    const int jobCount = 50;
	
    for (int i = 0; i < jobCount; ++i)
    {
        manager.PushJob(Job, 0);
    }
	
	while (IsJobManagerBusy(&manager))
    {
        thread_sleep(1);
    }
	
    CHECK_EQ(counter, jobCount);
	
	JobManagerShutDown(&manager);
}


TEST_CASE("job_manager multiple workers stress test")
{
	bJobsActive = true;
    SCRATCH();
	
    job_manager_t manager;
    manager.init(temp_arena, 4, 256);
	
    static volatile u32 counter;
    counter = 0;
	
    auto Job = [](void *)
    {
        MY_InterlockedIncrement(&counter);
    };
	
    const int jobCount = 200;
	
    for (int i = 0; i < jobCount; ++i)
    {
        manager.PushJob(Job, 0);
    }
	
    while (IsJobManagerBusy(&manager))
    {
        thread_sleep(1);
    }
	
    CHECK_EQ(counter, jobCount);
	
	
	JobManagerShutDown(&manager);
}




TEST_CASE("job_manager multiple workers stress test")
{
	bJobsActive = true;
    SCRATCH();
	
    job_manager_t manager;
    manager.init(temp_arena, 4, 256);
	
    static volatile u32 counter;
    counter = 0;
	
    auto Job = [](void *)
    {
        MY_InterlockedIncrement(&counter);
    };
	
    const int jobCount = 200;
	
    for (int i = 0; i < jobCount; ++i)
    {
        manager.PushJob(Job, 0);
    }
	
    while (IsJobManagerBusy(&manager))
    {
        thread_sleep(1);
    }
	
    CHECK_EQ(counter, jobCount);
	
	
	JobManagerShutDown(&manager);
}

TEST_CASE("job_manager capacity plus one")
{
    bJobsActive = true;
    SCRATCH();
	
    job_manager_t manager;
    const int capacity = 16;
    manager.init(temp_arena, 2, capacity);
	
    volatile u32 counter = 0;
	
    auto Job = [](void* data)
    {
        volatile u32 *c = (volatile u32*)data;
        MY_InterlockedIncrement(c);
    };
	
    for (int i = 0; i < capacity + 1; ++i)
        manager.PushJob(Job, (void*)&counter);
	
    while (manager.completed_jobs != manager.requested_jobs)
        thread_sleep(0);
	
    JobManagerShutDown(&manager);
	
    CHECK_EQ(counter, capacity + 1);
}

TEST_CASE("job_manager zero jobs")
{
    bJobsActive = true;
    SCRATCH();
	
    job_manager_t manager;
    manager.init(temp_arena, 2, 16);
	
    // No jobs pushed
	
    thread_sleep(10);
	
    JobManagerShutDown(&manager);
	
    CHECK(true); // just ensure no deadlock
}

TEST_CASE("job_manager shutdown while busy")
{
    bJobsActive = true;
    SCRATCH();
	
    job_manager_t manager;
    manager.init(temp_arena, 4, 128);
	
    volatile u32 counter = 0;
	
    auto Job = [](void* data)
    {
        volatile u32 *c = (volatile u32*)data;
        thread_sleep(5);
        MY_InterlockedIncrement(c);
    };
	
    for (int i = 0; i < 50; ++i)
        manager.PushJob(Job, (void*)&counter);
	
    // Immediately shutdown
    JobManagerShutDown(&manager);
	
    CHECK(counter <= 50);
}

TEST_SUITE_END();