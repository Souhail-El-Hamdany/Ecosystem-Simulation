#pragma once

// Built-in correctness checks, run via `--selftest`.
// Returns a process exit code: 0 on success, 1 on any failure.
namespace SelfTest {
	int runAll();
}
