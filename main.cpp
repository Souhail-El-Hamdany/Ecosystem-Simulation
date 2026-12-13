#include <SFML/Graphics.hpp>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
#include "Simulation.h"
#include "Renderer.h"
#include "SelfTest.h"
#include "EcosystemConfig.h"

namespace {

struct CliArgs {
	bool headless = false;
	bool selftest = false;
	bool bench = false;
	int ticks = 36000; // 600 sim-seconds at 60 Hz
	unsigned int seed = EcosystemConfig::SIMULATION_SEED;
	bool randomSeed = false;
	std::string csvPath;
};

void printUsage(const char* argv0) {
	std::cout << "Usage: " << argv0 << " [options]\n"
		<< "  (no options)   launch the interactive SFML window\n"
		<< "  --headless     run --ticks fixed steps without a window, then exit\n"
		<< "  --selftest     run built-in correctness checks and exit\n"
		<< "  --bench        with --headless, report wall-clock timing per tick\n"
		<< "  --ticks N      number of fixed steps for --headless (default 36000)\n"
		<< "  --seed S       RNG seed, or 'random' for a random seed (default "
		<< EcosystemConfig::SIMULATION_SEED << ")\n"
		<< "  --csv PATH     output CSV path (default: next to the exe)\n";
}

bool parseArgs(int argc, char* argv[], CliArgs& args) {
	for (int i = 1; i < argc; ++i) {
		const std::string arg = argv[i];
		auto nextValue = [&]() -> const char* {
			return (i + 1 < argc) ? argv[++i] : nullptr;
		};
		if (arg == "--headless") {
			args.headless = true;
		}
		else if (arg == "--selftest") {
			args.selftest = true;
		}
		else if (arg == "--bench") {
			args.bench = true;
		}
		else if (arg == "--ticks") {
			const char* v = nextValue();
			if (!v) return false;
			args.ticks = std::atoi(v);
		}
		else if (arg == "--seed") {
			const char* v = nextValue();
			if (!v) return false;
			if (std::string(v) == "random") {
				args.randomSeed = true;
			}
			else {
				args.seed = static_cast<unsigned int>(std::strtoul(v, nullptr, 10));
			}
		}
		else if (arg == "--csv") {
			const char* v = nextValue();
			if (!v) return false;
			args.csvPath = v;
		}
		else {
			return false;
		}
	}
	return args.ticks > 0;
}

int runHeadless(const CliArgs& args, unsigned int seed) {
	Simulation sim(1.0f, sf::Clock());
	sim.startSim(seed, args.csvPath);

	const auto wallStart = std::chrono::steady_clock::now();
	for (int i = 0; i < args.ticks; ++i) {
		sim.stepFixed();
	}
	const double wallSeconds =
		std::chrono::duration<double>(std::chrono::steady_clock::now() - wallStart).count();
	sim.save();

	const EcosystemStats stats = sim.getStats();
	std::cout << "Headless run finished: " << args.ticks << " ticks ("
		<< sim.getSimTime() << " sim-seconds)\n"
		<< "  prey=" << stats.preyCount
		<< " predators=" << stats.predatorCount
		<< " plants=" << stats.vegetationCount
		<< " births=" << stats.births
		<< " deaths=" << stats.deaths << "\n";
	if (args.bench) {
		std::cout << "  wall time: " << wallSeconds << " s ("
			<< (wallSeconds * 1000.0 / static_cast<double>(args.ticks)) << " ms/tick)\n";
	}
	return 0;
}

} // namespace

int main(int argc, char* argv[]) {
	CliArgs args;
	if (!parseArgs(argc, argv, args)) {
		printUsage(argv[0]);
		return 1;
	}

	if (args.selftest) {
		return SelfTest::runAll();
	}

	unsigned int seed = args.randomSeed ? std::random_device{}() : args.seed;
	if (args.randomSeed) {
		std::cout << "Random seed: " << seed << "\n";
	}
	if (args.headless || args.bench) {
		return runHeadless(args, seed);
	}

	sf::RenderWindow window(sf::VideoMode({ 800, 800 }), "Ecosystem Simulation");
	Simulation sim(1.0f, sf::Clock());
	Renderer renderer(window, sim, sim.getEcosystem().getTerrain());

	sim.startSim(seed, args.csvPath);
	while (window.isOpen()) {
		while (const std::optional event = window.pollEvent()) {
			if (event->is<sf::Event::Closed>()) {
				window.close();
			}

			if (const auto* keyEvent = event->getIf<sf::Event::KeyPressed>()) {
				if (keyEvent->code == sf::Keyboard::Key::Space) {
					sim.togglePause(); // Toggle the paused state of the simulation
				}
				if (keyEvent->code == sf::Keyboard::Key::Up) {
					sim.setTimeScale(sim.getTimeScale() + 0.5f); // Increase the time scale
				}
				if (keyEvent->code == sf::Keyboard::Key::Down) {
					sim.setTimeScale(sim.getTimeScale() - 0.5f); // Decrease the time scale
				}
				if (keyEvent->code == sf::Keyboard::Key::Escape) {
					window.close(); // Close the window
				}
				if (keyEvent->code == sf::Keyboard::Key::R) {
					sim.startSim(seed, args.csvPath); // Restart with the same seed
				}
				if (keyEvent->code == sf::Keyboard::Key::N) {
					seed = std::random_device{}();
					std::cout << "Random seed: " << seed << "\n";
					sim.startSim(seed, args.csvPath); // Restart with a new random seed
				}
			}
		}

		sim.update();
		renderer.render();
	}

	sim.save();
	return 0;
}
