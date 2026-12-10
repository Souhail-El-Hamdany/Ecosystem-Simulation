#pragma once

#include <algorithm>
#include <chrono>
#include <iostream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace timer_detail {

struct TimerStats {
	double totalUs = 0.0;
	long long count = 0;
};

// Singleton registry that accumulates timings and prints a report
// once per second of wall-clock time.
class TimerRegistry {
public:
	static TimerRegistry& instance() {
		static TimerRegistry registry;
		return registry;
	}

	void add(std::string_view name, double microseconds) {
		auto& stats = stats_[name];
		stats.totalUs += microseconds;
		stats.count++;
		maybeReport();
	}

private:
	TimerRegistry() = default;

	std::unordered_map<std::string_view, TimerStats> stats_;
	std::chrono::steady_clock::time_point lastReport_ = std::chrono::steady_clock::now();

	void maybeReport() {
		const auto now = std::chrono::steady_clock::now();
		if (std::chrono::duration<double>(now - lastReport_).count() < 1.0) {
			return;
		}
		lastReport_ = now;

		std::vector<std::pair<std::string_view, TimerStats>> entries(stats_.begin(), stats_.end());
		std::sort(entries.begin(), entries.end(),
			[](const auto& a, const auto& b) { return a.second.totalUs > b.second.totalUs; });

		double grandTotalUs = 0.0;
		for (const auto& [name, stats] : entries) {
			grandTotalUs += stats.totalUs;
		}

		std::cout << "\n===== Timer report (last ~1s) =====\n";
		for (const auto& [name, stats] : entries) {
			const double ms = stats.totalUs / 1000.0;
			const double avgUs = stats.count > 0 ? stats.totalUs / static_cast<double>(stats.count) : 0.0;
			std::cout << name << ": " << ms << " ms total, "
				<< stats.count << " calls, " << avgUs << " us/call\n";
		}
		std::cout << "TOTAL instrumented: " << grandTotalUs / 1000.0 << " ms\n" << std::flush;
		stats_.clear();
	}
};

} // namespace timer_detail

// RAII timer: records elapsed time under `name` when the scope exits.
// Usage: ScopedTimer timer("sectionName");
class ScopedTimer {
public:
	explicit ScopedTimer(std::string_view name)
		: name_(name), start_(std::chrono::steady_clock::now()) {}

	~ScopedTimer() {
		const double us = std::chrono::duration<double, std::micro>(
			std::chrono::steady_clock::now() - start_).count();
		timer_detail::TimerRegistry::instance().add(name_, us);
	}

	ScopedTimer(const ScopedTimer&) = delete;
	ScopedTimer& operator=(const ScopedTimer&) = delete;

private:
	std::string_view name_;
	std::chrono::steady_clock::time_point start_;
};
