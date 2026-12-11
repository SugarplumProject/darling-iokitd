// Copyright (C) 2026 Lubos Dolezel
//
// Guest test (Darling, iokitd running; also runs on macOS): IOSurfaceRoot is its own user client, so opening
// it must not take away the service's own send right. Three rounds of:
//   - IOServiceGetMatchingService for IOSurfaceRoot returns a service in under 1000 ms;
//   - IOServiceOpen(type 0) succeeds;
//   - while that connection is open, a second lookup (the second application) also returns a service in
//     under 1000 ms;
//   - the connection is closed and both services released.
// The test does not depend on the process id of iokitd.
// Prints PASS or the FAIL lines; exit status 0 on PASS.
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <mach/mach_time.h>
#include <stdio.h>
#include <stdlib.h>

static int failures;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); failures++; } } while (0)

static double lookup(io_service_t* out)
{
	mach_timebase_info_data_t tb;
	mach_timebase_info(&tb);
	uint64_t t = mach_absolute_time();
	*out = IOServiceGetMatchingService(kIOMasterPortDefault, IOServiceMatching("IOSurfaceRoot"));
	return (double) (mach_absolute_time() - t) * tb.numer / tb.denom / 1e6;
}

int main(void)
{
	for (int round = 0; round < 3; round++) {
		io_service_t first = IO_OBJECT_NULL, second = IO_OBJECT_NULL;
		double ms = lookup(&first);
		CHECK(first != IO_OBJECT_NULL, "round %d: first lookup returned 0", round);
		CHECK(ms < 1000, "round %d: first lookup took %.0f ms", round, ms);
		if (first == IO_OBJECT_NULL)
			continue;

		io_connect_t conn = IO_OBJECT_NULL;
		kern_return_t kr = IOServiceOpen(first, mach_task_self(), 0, &conn);
		CHECK(kr == KERN_SUCCESS && conn != IO_OBJECT_NULL, "round %d: IOServiceOpen kr=0x%x", round, kr);

		ms = lookup(&second);
		CHECK(second != IO_OBJECT_NULL, "round %d: lookup with the connection open returned 0", round);
		CHECK(ms < 1000, "round %d: lookup with the connection open took %.0f ms", round, ms);

		if (conn != IO_OBJECT_NULL)
			IOServiceClose(conn);
		if (second != IO_OBJECT_NULL)
			IOObjectRelease(second);
		IOObjectRelease(first);
	}
	printf(failures ? "FAILED (%d)\n" : "PASS\n", failures);
	return failures ? 1 : 0;
}
