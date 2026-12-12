#include "SelfTest.h"

#include "Genome.h"
#include "spatialGrid.h"
#include "Prey.h"
#include "Ecosystem.h"
#include "EcosystemConfig.h"
#include "EcosystemStats.h"

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace {

int g_failures = 0;

void check(bool ok, const std::string& name) {
	std::cout << (ok ? "PASS  " : "FAIL  ") << name << "\n";
	if (!ok) {
		++g_failures;
	}
}

// Squared toroidal distance, matching SpatialGrid::nearest.
float torusDist2(sf::Vector2f a, sf::Vector2f b, float w, float h) {
	float dx = std::fabs(a.x - b.x);
	dx = std::min(dx, w - dx);
	float dy = std::fabs(a.y - b.y);
	dy = std::min(dy, h - dy);
	return dx * dx + dy * dy;
}

Prey* bruteNearest(const std::vector<std::unique_ptr<Prey>>& prey, sf::Vector2f pos,
	float maxDist, float w, float h) {
	const float maxDist2 = maxDist * maxDist;
	Prey* best = nullptr;
	float bestDist2 = maxDist2;
	for (const auto& p : prey) {
		if (!p->isAlive()) {
			continue;
		}
		const float d2 = torusDist2(pos, p->getPosition(), w, h);
		if (d2 < bestDist2) {
			bestDist2 = d2;
			best = p.get();
		}
	}
	return best;
}

// Compares SpatialGrid::nearest against a brute-force toroidal scan.
// Returns the number of mismatches found.
int gridQueryMismatches(const std::vector<std::unique_ptr<Prey>>& prey,
	const SpatialGrid<Prey>& grid, sf::Vector2f pos, float radius,
	float w, float h) {
	Prey* expected = bruteNearest(prey, pos, radius, w, h);
	Prey* got = grid.nearest(pos, radius);
	if (expected == nullptr) {
		return got == nullptr ? 0 : 1;
	}
	if (got == nullptr) {
		return 1;
	}
	const float expectedD2 = torusDist2(pos, expected->getPosition(), w, h);
	const float gotD2 = torusDist2(pos, got->getPosition(), w, h);
	return std::fabs(expectedD2 - gotD2) < 1e-3f ? 0 : 1;
}

void testSpatialGrid() {
	std::cout << "-- SpatialGrid::nearest vs brute force --\n";
	namespace cfg = EcosystemConfig;
	constexpr float W = 800.0f;
	constexpr float H = 800.0f;
	constexpr float CELL = cfg::GRID_CELL_SIZE;

	std::mt19937 gen(42);
	std::vector<std::unique_ptr<Prey>> prey;
	auto addPrey = [&](float x, float y) {
		prey.push_back(std::make_unique<Prey>(sf::Vector2f(x, y), cfg::PREY_INIT_ENERGY,
			Genome::createRandomPrey(gen), gen));
	};

	// Edge/corner placements exercise the toroidal wrap paths.
	addPrey(795.f, 795.f);
	addPrey(2.f, 2.f);
	addPrey(799.f, 1.f);
	addPrey(1.f, 799.f);
	addPrey(400.f, 400.f);
	std::uniform_real_distribution<float> px(0.0f, W);
	std::uniform_real_distribution<float> py(0.0f, H);
	for (int i = 0; i < 35; ++i) {
		addPrey(px(gen), py(gen));
	}

	SpatialGrid<Prey> grid(W, H, CELL);
	grid.rebuildGrid(prey);

	// Fixed edge queries: an object just across the wrap must be found.
	check(gridQueryMismatches(prey, grid, sf::Vector2f(1.f, 1.f), 150.f, W, H) == 0,
		"grid: query near corner sees wrapped objects");
	check(gridQueryMismatches(prey, grid, sf::Vector2f(795.f, 795.f), 5.f, W, H) == 0,
		"grid: query on occupied corner cell");
	check(grid.nearest(sf::Vector2f(400.f, 400.f), 0.001f) != nullptr,
		"grid: tiny radius still finds occupant");
	check(grid.nearest(sf::Vector2f(50.f, 50.f), 0.5f) == nullptr ||
		torusDist2(sf::Vector2f(50.f, 50.f),
			grid.nearest(sf::Vector2f(50.f, 50.f), 0.5f)->getPosition(), W, H) <= 0.25f,
		"grid: sub-cell radius respects distance bound");

	// Randomized queries across the whole torus.
	std::uniform_real_distribution<float> qx(0.0f, W);
	std::uniform_real_distribution<float> qy(0.0f, H);
	std::uniform_real_distribution<float> qr(10.0f, 250.0f);
	int mismatches = 0;
	for (int i = 0; i < 300; ++i) {
		mismatches += gridQueryMismatches(prey, grid,
			sf::Vector2f(qx(gen), qy(gen)), qr(gen), W, H);
	}
	check(mismatches == 0, "grid: 300 randomized queries match brute force");

	// Dead objects must be skipped even without a rebuild.
	prey[0]->die();
	prey[1]->die();
	prey[2]->die();
	mismatches = 0;
	for (int i = 0; i < 200; ++i) {
		mismatches += gridQueryMismatches(prey, grid,
			sf::Vector2f(qx(gen), qy(gen)), qr(gen), W, H);
	}
	check(mismatches == 0, "grid: dead objects filtered without rebuild");
}

Genome makeTestGenome(float offset) {
	Genome genome;
	genome.speed = 2.0f + offset;
	genome.maxAge = 300 + static_cast<int>(offset);
	genome.metabolismRate = 0.5f + offset * 0.1f;
	genome.detectionRange = 40.0f + offset * 10.0f;
	genome.maxEnergy = 120.0f + offset * 30.0f;
	genome.reproductionRate = 0.2f + offset * 0.05f;
	genome.reproductionThreshold = 60.0f + offset * 15.0f;
	genome.feedingRate = 0.8f + offset * 0.1f;
	genome.huntingSuccessRate = 0.2f + offset * 0.1f;
	genome.size = 4.0f + offset * 0.5f;
	genome.color = sf::Color(
		static_cast<std::uint8_t>(200 - static_cast<int>(offset * 20.0f)),
		static_cast<std::uint8_t>(120 - static_cast<int>(offset * 20.0f)),
		static_cast<std::uint8_t>(40 - static_cast<int>(offset * 20.0f)),
		255);
	return genome;
}

std::vector<float> genomeTraits(const Genome& genome) {
	return {
		genome.speed,
		static_cast<float>(genome.maxAge),
		genome.metabolismRate,
		genome.detectionRange,
		genome.maxEnergy,
		genome.reproductionRate,
		genome.reproductionThreshold,
		genome.feedingRate,
		genome.huntingSuccessRate,
		genome.size
	};
}

bool sameColor(const sf::Color& a, const sf::Color& b) {
	return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

void testInheritance() {
	std::cout << "-- Genome inheritance --\n";
	const Genome parent1 = makeTestGenome(0.0f);
	const Genome parent2 = makeTestGenome(1.0f);
	const std::vector<float> parent1Traits = genomeTraits(parent1);
	const std::vector<float> parent2Traits = genomeTraits(parent2);
	const std::size_t traitCount = parent1Traits.size();
	std::vector<int> fromParent1(traitCount, 0);
	std::vector<int> fromParent2(traitCount, 0);
	int colorFromParent1 = 0;
	int colorFromParent2 = 0;
	bool valid = true;

	std::mt19937 gen(2468);
	for (int i = 0; i < 256; ++i) {
		const Genome child = Genome::inherit(parent1, parent2, gen);
		const std::vector<float> childTraits = genomeTraits(child);
		for (std::size_t trait = 0; trait < traitCount; ++trait) {
			if (childTraits[trait] == parent1Traits[trait]) {
				++fromParent1[trait];
			}
			else if (childTraits[trait] == parent2Traits[trait]) {
				++fromParent2[trait];
			}
			else {
				valid = false;
			}
		}
		if (sameColor(child.color, parent1.color)) {
			++colorFromParent1;
		}
		else if (sameColor(child.color, parent2.color)) {
			++colorFromParent2;
		}
		else {
			valid = false;
		}
	}

	bool bothParentsContribute = colorFromParent1 > 0 && colorFromParent2 > 0;
	for (std::size_t trait = 0; trait < traitCount; ++trait) {
		bothParentsContribute = bothParentsContribute && fromParent1[trait] > 0 && fromParent2[trait] > 0;
	}
	check(valid, "inheritance: every child trait comes from a parent");
	check(bothParentsContribute, "inheritance: both parents contribute traits");
}

void testMutation() {
	std::cout << "-- Genome mutation --\n";
	namespace cfg = EcosystemConfig;
	const Genome parent = makeTestGenome(0.0f);
	const std::vector<float> parentTraits = genomeTraits(parent);
	const std::size_t traitCount = parentTraits.size();
	std::vector<int> changedTraits(traitCount, 0);
	int colorChanges = 0;
	bool boundsOk = true;

	std::mt19937 gen(1357);
	for (int i = 0; i < 512; ++i) {
		const Genome child = parent.mutate(gen);
		const std::vector<float> childTraits = genomeTraits(child);
		boundsOk = boundsOk &&
			child.speed >= cfg::GENOME_MIN_SPEED && child.speed <= cfg::GENOME_MAX_SPEED &&
			child.maxAge >= 1 && child.maxAge <= static_cast<int>(cfg::MAX_AGE) &&
			child.metabolismRate >= 0.1f && child.metabolismRate <= cfg::GENOME_MAX_METABOLISM &&
			child.detectionRange >= cfg::GENOME_MIN_DETECTION_RANGE && child.detectionRange <= cfg::GENOME_MAX_DETECTION_RANGE &&
			child.maxEnergy >= cfg::GENOME_MIN_MAX_ENERGY && child.maxEnergy <= cfg::GENOME_MAX_MAX_ENERGY &&
			child.reproductionRate >= cfg::GENOME_MIN_REPRODUCTION_RATE && child.reproductionRate <= cfg::GENOME_MAX_REPRODUCTION_RATE &&
			child.reproductionThreshold >= 1.0f && child.reproductionThreshold <= child.maxEnergy &&
			child.feedingRate >= cfg::GENOME_MIN_FEEDING_RATE && child.feedingRate <= cfg::GENOME_MAX_FEEDING_RATE &&
			child.huntingSuccessRate >= cfg::GENOME_MIN_HUNTING_SUCCESS_RATE && child.huntingSuccessRate <= cfg::GENOME_MAX_HUNTING_SUCCESS_RATE &&
			child.size >= cfg::GENOME_MIN_SIZE && child.size <= cfg::GENOME_MAX_SIZE &&
			child.color.a == parent.color.a;
		for (std::size_t trait = 0; trait < traitCount; ++trait) {
			if (childTraits[trait] != parentTraits[trait]) {
				++changedTraits[trait];
			}
		}
		if (!sameColor(child.color, parent.color)) {
			++colorChanges;
		}
	}

	const bool everyTraitMutated = std::all_of(changedTraits.begin(), changedTraits.end(),
		[](int count) { return count > 0; });
	check(boundsOk, "mutation: traits stay within configured bounds");
	check(everyTraitMutated, "mutation: every numeric trait can change");
	check(colorChanges > 0, "mutation: color channels can change");
}

void testDeterminism() {
	std::cout << "-- Determinism: two identical seeded runs --\n";
	constexpr float DT = 1.0f / 60.0f;
	constexpr int TICKS = 600;

	Ecosystem a(800.0f, 800.0f, 123u);
	Ecosystem b(800.0f, 800.0f, 123u);
	a.populate(50, 10, 80);
	b.populate(50, 10, 80);

	for (int i = 0; i < TICKS; ++i) {
		a.update(DT);
		b.update(DT);
	}

	const EcosystemStats sa = a.getStats();
	const EcosystemStats sb = b.getStats();
	const bool statsSame =
		sa.preyCount == sb.preyCount && sa.predatorCount == sb.predatorCount &&
		sa.vegetationCount == sb.vegetationCount && sa.births == sb.births &&
		sa.deaths == sb.deaths && sa.avgPreyEnergy == sb.avgPreyEnergy &&
		sa.avgPredatorEnergy == sb.avgPredatorEnergy;
	check(statsSame, "determinism: aggregate stats identical");

	std::vector<sf::Vector2f> aPred, aPrey, bPred, bPrey;
	a.getPositions(aPred, aPrey);
	b.getPositions(bPred, bPrey);
	const bool posSame = aPred.size() == bPred.size() && aPrey.size() == bPrey.size() &&
		std::equal(aPred.begin(), aPred.end(), bPred.begin(),
			[](const sf::Vector2f& x, const sf::Vector2f& y) {
				return x.x == y.x && x.y == y.y;
			}) &&
		std::equal(aPrey.begin(), aPrey.end(), bPrey.begin(),
			[](const sf::Vector2f& x, const sf::Vector2f& y) {
				return x.x == y.x && x.y == y.y;
			});
	check(posSame, "determinism: organism positions bit-identical");
}

void testStatsSane() {
	std::cout << "-- Stat sanity over 1200 ticks --\n";
	namespace cfg = EcosystemConfig;
	constexpr float DT = 1.0f / 60.0f;

	Ecosystem eco(800.0f, 800.0f, 7u);
	eco.populate(cfg::PREY_COUNT, cfg::PREDATOR_COUNT, cfg::PLANT_COUNT);

	bool countsOk = true;
	bool energiesOk = true;
	bool accountingOk = true;
	const int initialAnimals = cfg::PREY_COUNT + cfg::PREDATOR_COUNT;
	for (int t = 0; t < 1200; t += 60) {
		for (int i = 0; i < 60; ++i) {
			eco.update(DT);
		}
		const EcosystemStats s = eco.getStats();
		countsOk = countsOk && s.preyCount >= 0 && s.preyCount <= cfg::PREY_MAX_COUNT &&
			s.predatorCount >= 0 && s.predatorCount <= cfg::PREDATOR_MAX_COUNT &&
			s.vegetationCount >= 0 && s.vegetationCount <= cfg::PLANT_MAX_COUNT;
		energiesOk = energiesOk && !std::isnan(s.avgPreyEnergy) && !std::isinf(s.avgPreyEnergy) &&
			!std::isnan(s.avgPredatorEnergy) && !std::isinf(s.avgPredatorEnergy) &&
			s.avgPreyEnergy >= 0.0f && s.avgPreyEnergy <= cfg::PREY_MAX_ENERGY &&
			s.avgPredatorEnergy >= 0.0f && s.avgPredatorEnergy <= cfg::PREDATOR_MAX_ENERGY;
		// Every death must be accounted for by an initial animal or a birth.
		accountingOk = accountingOk && s.deaths <= initialAnimals + s.births;
	}
	check(countsOk, "stats: population counts stay within caps");
	check(energiesOk, "stats: average energies finite and within [0, maxEnergy]");
	check(accountingOk, "stats: deaths <= initial animals + births");
}

} // namespace

namespace SelfTest {

int runAll() {
	std::cout << "=== Ecosystem self-test ===\n";
	testSpatialGrid();
	testInheritance();
	testMutation();
	testDeterminism();
	testStatsSane();
	std::cout << "===========================\n";
	if (g_failures == 0) {
		std::cout << "SELFTEST PASSED\n";
		return 0;
	}
	std::cout << "SELFTEST FAILED (" << g_failures << " failure(s))\n";
	return 1;
}

} // namespace SelfTest
