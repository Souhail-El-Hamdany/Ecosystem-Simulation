#include "SelfTest.h"

#include "Genome.h"
#include "spatialGrid.h"
#include "Prey.h"
#include "Predator.h"
#include "Vegetation.h"
#include "Ecosystem.h"
#include "EcosystemConfig.h"
#include "EcosystemStats.h"
#include "TerrainField.h"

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

template<typename Pred>
Prey* bruteNearestFiltered(const std::vector<std::unique_ptr<Prey>>& prey, sf::Vector2f pos,
	float maxDist, float w, float h, Pred accept) {
	const float maxDist2 = maxDist * maxDist;
	Prey* best = nullptr;
	float bestDist2 = maxDist2;
	for (const auto& p : prey) {
		if (!p->isAlive() || !accept(p.get())) {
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

	// Predicate overload: nearest(pos, r, accept) must match a brute-force
	// scan applying the same filter.
	const auto acceptRightHalf = [](const Prey* p) {
		return p->getPosition().x >= W * 0.5f;
	};
	int predMismatches = 0;
	for (int i = 0; i < 200; ++i) {
		const sf::Vector2f q(qx(gen), qy(gen));
		const float r = qr(gen);
		Prey* expected = bruteNearestFiltered(prey, q, r, W, H, acceptRightHalf);
		Prey* got = grid.nearest(q, r, acceptRightHalf);
		if (expected == nullptr) {
			predMismatches += (got == nullptr) ? 0 : 1;
		}
		else if (got == nullptr) {
			predMismatches += 1;
		}
		else {
			const float eD2 = torusDist2(q, expected->getPosition(), W, H);
			const float gD2 = torusDist2(q, got->getPosition(), W, H);
			predMismatches += std::fabs(eD2 - gD2) < 1e-3f ? 0 : 1;
		}
	}
	check(predMismatches == 0, "grid: predicate overload matches filtered brute force");
}

void testGridMovementAndRemoval() {
	std::cout << "-- SpatialGrid: movement, staleness, removal --\n";
	namespace cfg = EcosystemConfig;
	constexpr float W = 800.0f;
	constexpr float H = 800.0f;
	constexpr float CELL = cfg::GRID_CELL_SIZE;

	std::mt19937 gen(7);
	std::vector<std::unique_ptr<Prey>> prey;
	auto addPrey = [&](float x, float y) {
		prey.push_back(std::make_unique<Prey>(sf::Vector2f(x, y), cfg::PREY_INIT_ENERGY,
			Genome::createRandomPrey(gen), gen));
	};

	// Two prey in opposite corners of the 8x8 grid (cell size 100).
	addPrey(150.f, 150.f); // cell (1,1)
	addPrey(650.f, 650.f); // cell (6,6)

	SpatialGrid<Prey> grid(W, H, CELL);
	grid.rebuildGrid(prey);

	// Drift inside the same cell: cell membership is unchanged and
	// nearest() measures live positions, so queries stay consistent
	// without a rebuild.
	prey[0]->setPosition(sf::Vector2f(160.f, 155.f));
	check(grid.nearest(sf::Vector2f(160.f, 155.f), 5.f) == prey[0].get(),
		"grid: same-cell move needs no rebuild");

	// Cross a cell boundary without rebuilding: the object is still filed
	// under its old cell, so a query at its new position misses it. This is
	// the staleness window the update pipeline's rebuild points bound.
	prey[0]->setPosition(sf::Vector2f(750.f, 750.f)); // cell (7,7), stored in (1,1)
	check(grid.nearest(sf::Vector2f(750.f, 750.f), 10.f) == nullptr &&
		bruteNearest(prey, sf::Vector2f(750.f, 750.f), 10.f, W, H) == prey[0].get(),
		"grid: cross-cell move invisible until rebuild");
	// The stale cell entry must not produce false hits either: the distance
	// check uses the live (toroidal) position, so the old cell finds nothing.
	check(grid.nearest(sf::Vector2f(150.f, 150.f), 10.f) == nullptr,
		"grid: stale cell entry yields no false positive");

	grid.rebuildGrid(prey);
	check(grid.nearest(sf::Vector2f(750.f, 750.f), 10.f) == prey[0].get(),
		"grid: rebuild restores consistency after cell crossing");

	// Fill out the population for the pipeline simulation below.
	std::uniform_real_distribution<float> px(0.0f, W);
	std::uniform_real_distribution<float> py(0.0f, H);
	for (int i = 0; i < 30; ++i) {
		addPrey(px(gen), py(gen));
	}
	grid.rebuildGrid(prey);

	// Removal: an object erased from the source vector must not be returned
	// once the grid is rebuilt (the pipeline never queries between removal
	// and rebuild - cleanup runs after all sensing).
	Prey* removed = prey[0].get();
	prey.erase(prey.begin());
	grid.rebuildGrid(prey);
	check(grid.nearest(sf::Vector2f(750.f, 750.f), 10.f) != removed,
		"grid: removed object not returned after rebuild");

	// Simulated update pipeline: organisms move every "frame" (positions
	// wrapped toroidally like handleBoundaries), the grid is rebuilt once
	// before queries - matching update()'s ordering - and every query must
	// agree with a brute-force scan of live positions.
	std::uniform_real_distribution<float> step(-40.f, 40.f);
	std::uniform_real_distribution<float> qx(0.0f, W);
	std::uniform_real_distribution<float> qy(0.0f, H);
	std::uniform_real_distribution<float> qr(5.f, 200.f);
	int mismatches = 0;
	for (int frame = 0; frame < 30; ++frame) {
		for (auto& p : prey) {
			sf::Vector2f pos = p->getPosition() + sf::Vector2f(step(gen), step(gen));
			pos.x = std::fmod(pos.x, W);
			if (pos.x < 0.0f) pos.x += W;
			pos.y = std::fmod(pos.y, H);
			if (pos.y < 0.0f) pos.y += H;
			p->setPosition(pos);
		}
		grid.rebuildGrid(prey);
		for (int q = 0; q < 20; ++q) {
			mismatches += gridQueryMismatches(prey, grid,
				sf::Vector2f(qx(gen), qy(gen)), qr(gen), W, H);
		}
	}
	check(mismatches == 0, "grid: rebuild-then-query pipeline stays consistent");
}

Genome makeTestGenome(float offset) {
	Genome genome;
	genome.speed = 2.0f + offset;
	genome.acceleration = 4.0f + offset * 2.0f;
	genome.maxAge = 300 + static_cast<int>(offset);
	genome.adultAge = 50.0f + offset;
	genome.metabolismRate = 0.5f + offset * 0.1f;
	genome.detectionRange = 40.0f + offset * 10.0f;
	genome.maxEnergy = 120.0f + offset * 30.0f;
	genome.reproductionRate = 0.2f + offset * 0.05f;
	genome.reproductionThreshold = 60.0f + offset * 15.0f;
	genome.feedingRate = 0.8f + offset * 0.1f;
	genome.threatRange = 30.0f + offset * 5.0f;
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
		genome.acceleration,
		static_cast<float>(genome.maxAge),
		static_cast<float>(genome.adultAge),
		genome.metabolismRate,
		genome.detectionRange,
		genome.maxEnergy,
		genome.reproductionRate,
		genome.reproductionThreshold,
		genome.feedingRate,
		genome.threatRange,
		genome.huntingSuccessRate,
		genome.size
	};
}

bool sameColor(const sf::Color& a, const sf::Color& b) {
	return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}


void testTerrain() {
	std::cout << "-- TerrainField --\n";
	namespace cfg = EcosystemConfig;
	constexpr float W = 800.0f;
	constexpr float H = 800.0f;
	constexpr int COLS = static_cast<int>(W / cfg::TERRAIN_CELL_SIZE);
	constexpr int ROWS = static_cast<int>(H / cfg::TERRAIN_CELL_SIZE);

	TerrainField terrain(W, H, 42u);
	const auto& map = terrain.GetTerrainMap();

	check(static_cast<int>(map.size()) == ROWS &&
		static_cast<int>(map[0].size()) == COLS,
		"terrain: map dimensions match world / cell size");

	// Type fractions should roughly match the configured shares.
	int counts[4] = { 0, 0, 0, 0 };
	for (const auto& row : map) {
		for (CellType cell : row) {
			++counts[static_cast<int>(cell)];
		}
	}
	const int total = COLS * ROWS;
	const float tol = 0.10f;
	const float expected[4] = {
		cfg::TERRAIN_WATER_FRACTION, cfg::TERRAIN_FERTILE_FRACTION,
		cfg::TERRAIN_NORMAL_FRACTION, cfg::TERRAIN_IMPASSABLE_FRACTION
	};
	bool fractionsOk = true;
	for (int i = 0; i < 4; ++i) {
		fractionsOk = fractionsOk &&
			std::fabs(static_cast<float>(counts[i]) / total - expected[i]) <= tol;
	}
	check(fractionsOk, "terrain: cell type fractions near configured shares");

	// Toroidal lookup: positions outside the world wrap onto the same cells.
	const sf::Vector2f p(123.0f, 456.0f);
	const CellType base = terrain.GetTerrainType(p);
	check(terrain.GetTerrainType(p + sf::Vector2f(W, H)) == base &&
		terrain.GetTerrainType(p - sf::Vector2f(W, H)) == base,
		"terrain: lookup wraps by whole world size");
	check(terrain.GetTerrainType(sf::Vector2f(-10.0f, -10.0f)) ==
		terrain.GetTerrainType(sf::Vector2f(W - 10.0f, H - 10.0f)),
		"terrain: negative positions wrap to far corner");

	// Out-of-range coordinates must not crash and must stay consistent.
	check(terrain.GetTerrainType(sf::Vector2f(W, H)) ==
		terrain.GetTerrainType(sf::Vector2f(0.0f, 0.0f)),
		"terrain: (width,height) wraps to origin");

	// Passability must agree with the cell type everywhere on a sample grid.
	bool passableOk = true;
	for (float x = 1.0f; x < W; x += 37.0f) {
		for (float y = 1.0f; y < H; y += 41.0f) {
			const CellType t = terrain.GetTerrainType(sf::Vector2f(x, y));
			const bool expectPassable = t != CellType::IMPASSABLE && t != CellType::WATER;
			if (terrain.isPassable(sf::Vector2f(x, y)) != expectPassable) {
				passableOk = false;
			}
		}
	}
	check(passableOk, "terrain: isPassable matches cell type on sample grid");

	// Ecosystem exposes the same field; identical seeds give identical maps.
	Ecosystem ecoA(W, H, 7u);
	Ecosystem ecoB(W, H, 7u);
	Ecosystem ecoC(W, H, 8u);
	const auto& mapA = ecoA.getTerrain().GetTerrainMap();
	const auto& mapB = ecoB.getTerrain().GetTerrainMap();
	const auto& mapC = ecoC.getTerrain().GetTerrainMap();
	check(mapA == mapB, "terrain: same seed produces identical map");
	check(mapA != mapC, "terrain: different seed produces different map");

	// Invariant: after populate + several updates, no organism may sit on an
	// impassable cell (spawn gating + terrain-checked movement + spawn checks).
	Ecosystem eco(W, H, 5u);
	eco.populate(40, 10, 60);
	constexpr float DT = 1.0f / 60.0f;
	for (int i = 0; i < 600; ++i) {
		eco.update(DT);
	}
	std::vector<sf::Vector2f> predPos, preyPos, plantPos;
	eco.getPositions(predPos, preyPos);
	eco.getPlantPositions(plantPos);
	bool allPassable = true;
	auto checkPassable = [&](const std::vector<sf::Vector2f>& pts) {
		for (const auto& pt : pts) {
			if (!eco.getTerrain().isPassable(pt)) {
				allPassable = false;
			}
		}
	};
	checkPassable(predPos);
	checkPassable(preyPos);
	checkPassable(plantPos);
	check(allPassable, "terrain: no organism ends up on impassable cells");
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
			child.acceleration >= cfg::GENOME_MIN_ACCELERATION && child.acceleration <= cfg::GENOME_MAX_ACCELERATION &&
			child.maxAge >= 1 && child.maxAge <= static_cast<int>(cfg::MAX_AGE) &&
			child.adultAge >= 1.0f && child.adultAge <= static_cast<float>(cfg::MAX_AGE) &&
			child.adultAge <= static_cast<float>(child.maxAge) &&
			child.metabolismRate >= 0.1f && child.metabolismRate <= cfg::GENOME_MAX_METABOLISM &&
			child.detectionRange >= cfg::GENOME_MIN_DETECTION_RANGE && child.detectionRange <= cfg::GENOME_MAX_DETECTION_RANGE &&
			child.maxEnergy >= cfg::GENOME_MIN_MAX_ENERGY && child.maxEnergy <= cfg::GENOME_MAX_MAX_ENERGY &&
			child.reproductionRate >= cfg::GENOME_MIN_REPRODUCTION_RATE && child.reproductionRate <= cfg::GENOME_MAX_REPRODUCTION_RATE &&
			child.reproductionThreshold >= 1.0f && child.reproductionThreshold <= child.maxEnergy &&
			child.feedingRate >= cfg::GENOME_MIN_FEEDING_RATE && child.feedingRate <= cfg::GENOME_MAX_FEEDING_RATE &&
			child.threatRange >= cfg::GENOME_MIN_THREAT_RANGE && child.threatRange <= cfg::GENOME_MAX_THREAT_RANGE &&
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

	a.calculateAvgs();
	b.calculateAvgs();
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
		eco.calculateAvgs();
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

void testAdultAgeGate() {
	std::cout << "-- Adult age reproduction gate --\n";
	namespace cfg = EcosystemConfig;

	Ecosystem eco(800.0f, 800.0f, 99u);
	eco.populate(0, 0, 0);
	std::mt19937 gen(1234);
	const Genome genome = makeTestGenome(0.0f);

	Prey juvenilePrey(sf::Vector2f(10.0f, 10.0f), 100.0f, genome, gen);
	Predator juvenilePredator(sf::Vector2f(20.0f, 20.0f), 100.0f, genome, gen);
	Vegetation juvenilePlant(sf::Vector2f(30.0f, 30.0f), cfg::PLANT_INIT_ENERGY,
		cfg::PLANT_MAX_ENERGY, cfg::PLANT_REGEN_RATE, 1.0f, cfg::PLANT_REPRO_THRESHOLD, 0);

	eco.reproduce(juvenilePrey);
	eco.reproduce(juvenilePredator);
	eco.reproduce(juvenilePlant);

	EcosystemStats juvenileStats = eco.getStats();
	std::vector<sf::Vector2f> plantPositions;
	eco.getPlantPositions(plantPositions);
	check(juvenileStats.births == 0 && juvenileStats.preyCount == 0 && juvenileStats.predatorCount == 0,
		"adult age: juveniles cannot reproduce");
	check(plantPositions.empty(), "adult age: juvenile plant cannot bud");

	juvenilePrey.updateAge(genome.adultAge);
	juvenilePredator.updateAge(genome.adultAge);
	juvenilePlant.regenerate(cfg::PLANT_ADULT_AGE);

	eco.reproduce(juvenilePrey);
	eco.reproduce(juvenilePredator);
	eco.reproduce(juvenilePlant);

	EcosystemStats adultStats = eco.getStats();
	eco.getPlantPositions(plantPositions);
	check(adultStats.births == 2 && adultStats.preyCount == 1 && adultStats.predatorCount == 1,
		"adult age: adults can reproduce");
	check(plantPositions.size() == 1, "adult age: adult plant can bud");
}

void testPlantCellCap() {
	std::cout << "-- Plant per-terrain-cell cap --\n";
	namespace cfg = EcosystemConfig;

	Ecosystem eco(800.0f, 800.0f, 77u);
	eco.populate(0, 0, 0);

	// Find a passable spot for the parent plant.
	sf::Vector2f parentPos;
	bool found = false;
	for (float x = 20.0f; x < 800.0f && !found; x += 40.0f) {
		for (float y = 20.0f; y < 800.0f && !found; y += 40.0f) {
			if (eco.getTerrain().isPassable(sf::Vector2f(x, y))) {
				parentPos = sf::Vector2f(x, y);
				found = true;
			}
		}
	}
	check(found, "plant cap: found passable parent position");
	if (!found) {
		return;
	}

	// Adult, wealthy parent that can afford every bud; reproduce() itself
	// is not probabilistic (the roll lives in plantSpawning), so each call
	// attempts exactly one bud within PLANT_SPAWN_RADIUS of the parent.
	Vegetation parent(parentPos, 1.0e6f, 1.0e6f, 0.0f, 0.0f, 1.0f, 0);
	parent.regenerate(cfg::PLANT_ADULT_AGE);

	constexpr int ATTEMPTS = 600;
	for (int i = 0; i < ATTEMPTS; ++i) {
		eco.reproduce(parent);
	}

	std::vector<sf::Vector2f> positions;
	eco.getPlantPositions(positions);
	// Children land within ~1 cell of the parent (toroidally), so at most
	// 3x3 cells * PLANT_MAX_PER_CELL plants can ever exist. Without the cap
	// all 600 attempts would succeed.
	check(!positions.empty() && positions.size() < 400,
		"plant cap: budding saturates below attempt count");

	// Independent recount: no terrain cell may exceed the cap.
	std::vector<int> perCell(eco.getTerrain().getCellCount(), 0);
	for (const auto& pos : positions) {
		++perCell[eco.getTerrain().getCellIndex(pos)];
	}
	const int maxPerCell = *std::max_element(perCell.begin(), perCell.end());
	check(maxPerCell <= cfg::PLANT_MAX_PER_CELL,
		"plant cap: no terrain cell exceeds PLANT_MAX_PER_CELL");
}

// Finds a TerrainField seed whose passable cells split into at least two
// connected components, so reachability checks have something to reject.
// Returns false if no seed in the search range fragments.
bool findFragmentedTerrain(float w, float h, TerrainField& out,
	int& compA, int& compB) {
	for (unsigned int seed = 0; seed < 64; ++seed) {
		TerrainField t(w, h, seed);
		int a = -1;
		int b = -1;
		for (int i = 0; i < t.getCellCount() && b < 0; ++i) {
			const int c = t.getComponent(i);
			if (c < 0) {
				continue;
			}
			if (a < 0) {
				a = c;
			}
			else if (c != a) {
				b = c;
			}
		}
		if (b >= 0) {
			out = std::move(t);
			compA = a;
			compB = b;
			return true;
		}
	}
	return false;
}

void testTerrainComponents() {
	std::cout << "-- TerrainField connected components --\n";
	namespace cfg = EcosystemConfig;
	constexpr float W = 800.0f;
	constexpr float H = 800.0f;
	constexpr int CELL = cfg::TERRAIN_CELL_SIZE;
	constexpr int COLS = static_cast<int>(W / CELL);
	constexpr int ROWS = static_cast<int>(H / CELL);

	TerrainField terrain(W, H, 0u);
	int compA = -1;
	int compB = -1;
	check(findFragmentedTerrain(W, H, terrain, compA, compB),
		"components: terrain fragments into multiple passable components");
	if (compB < 0) {
		return;
	}

	int idxA = -1;
	int idxA2 = -1;
	int idxB = -1;
	int idxBarrier = -1;
	const auto& map = terrain.GetTerrainMap();
	bool labelsOk = true;
	for (int y = 0; y < ROWS; ++y) {
		for (int x = 0; x < COLS; ++x) {
			const int idx = y * COLS + x;
			const int c = terrain.getComponent(idx);
			const bool passable = map[y][x] != CellType::WATER &&
				map[y][x] != CellType::IMPASSABLE;
			if (passable != (c >= 0)) {
				labelsOk = false;
			}
			if (c == compA && idxA < 0) {
				idxA = idx;
			}
			else if (c == compA && idxA2 < 0) {
				idxA2 = idx;
			}
			else if (c == compB && idxB < 0) {
				idxB = idx;
			}
			else if (c < 0 && idxBarrier < 0) {
				idxBarrier = idx;
			}
		}
	}
	check(labelsOk, "components: passable cells labeled, water/rock unlabeled");
	check(idxA >= 0 && idxA2 >= 0 && idxB >= 0 && idxBarrier >= 0,
		"components: found cells in both components plus a barrier");

	const auto center = [CELL, COLS](int idx) {
		return sf::Vector2f(
			static_cast<float>(idx % COLS) * CELL + CELL * 0.5f,
			static_cast<float>(idx / COLS) * CELL + CELL * 0.5f);
	};
	const sf::Vector2f posA = center(idxA);
	const sf::Vector2f posB = center(idxB);
	const sf::Vector2f posW = center(idxBarrier);

	check(terrain.isReachable(posA, posA),
		"components: same cell reachable");
	check(idxA2 >= 0 && terrain.isReachable(posA, center(idxA2)),
		"components: same component reachable across cells");
	check(!terrain.isReachable(posA, posB),
		"components: different components unreachable");
	check(terrain.isReachable(posA, posB) == terrain.isReachable(posB, posA),
		"components: reachability symmetric");
	check(!terrain.isReachable(posA, posW) && !terrain.isReachable(posW, posA),
		"components: barrier cell unreachable both ways");
	check(terrain.isReachable(posA + sf::Vector2f(W, H), posB + sf::Vector2f(W, H)) ==
		terrain.isReachable(posA, posB),
		"components: whole-world offset preserves reachability");
}

void testReachabilitySensing() {
	std::cout << "-- Reachability filters sensed targets --\n";
	namespace cfg = EcosystemConfig;
	constexpr float W = 800.0f;
	constexpr float H = 800.0f;
	constexpr int CELL = cfg::TERRAIN_CELL_SIZE;
	constexpr int COLS = static_cast<int>(W / CELL);

	TerrainField terrain(W, H, 0u);
	int compA = -1;
	int compB = -1;
	check(findFragmentedTerrain(W, H, terrain, compA, compB),
		"sensing: found terrain with multiple components");
	if (compB < 0) {
		return;
	}

	int idxA = -1;
	int idxB = -1;
	for (int i = 0; i < terrain.getCellCount(); ++i) {
		const int c = terrain.getComponent(i);
		if (c == compA && idxA < 0) {
			idxA = i;
		}
		else if (c == compB && idxB < 0) {
			idxB = i;
		}
	}
	const auto center = [CELL, COLS](int idx) {
		return sf::Vector2f(
			static_cast<float>(idx % COLS) * CELL + CELL * 0.5f,
			static_cast<float>(idx / COLS) * CELL + CELL * 0.5f);
	};
	const sf::Vector2f posA = center(idxA);
	const sf::Vector2f posB = center(idxB);

	// Two plants, both well inside sensing range: one shares the query's
	// component, the other sits behind the barrier. This mirrors the
	// predicate senseFood passes to plantGrid.nearest.
	std::vector<std::unique_ptr<Vegetation>> plants;
	plants.push_back(std::make_unique<Vegetation>(
		posA, 100.0f, 100.0f, 0.0f, 0.0f, 1.0f, 0));
	plants.push_back(std::make_unique<Vegetation>(
		posB, 100.0f, 100.0f, 0.0f, 0.0f, 1.0f, 0));

	SpatialGrid<Vegetation> grid(W, H, cfg::GRID_CELL_SIZE);
	grid.rebuildGrid(plants);

	const auto reachableFromA = [&](const Vegetation* v) {
		return terrain.isReachable(posA, v->getPosition());
	};

	check(grid.nearest(posA, 5000.0f, reachableFromA) == plants[0].get(),
		"sensing: unreachable plant across barrier is not returned");

	// With the reachable plant dead, the barrier plant must still be
	// filtered - nearest returns nullptr rather than falling back to it.
	plants[0]->consume(1.0e9f);
	check(grid.nearest(posA, 5000.0f, reachableFromA) == nullptr,
		"sensing: no reachable target yields nullptr, not the walled-off plant");

	// Control: from the other component the roles reverse.
	const auto reachableFromB = [&](const Vegetation* v) {
		return terrain.isReachable(posB, v->getPosition());
	};
	check(grid.nearest(posB, 5000.0f, reachableFromB) == plants[1].get(),
		"sensing: plant reachable from its own component is sensed");
}

} // namespace

namespace SelfTest {

// Cached-target consistency: senseThreat/senseFood/senseQuarry store a raw
// pointer plus a re-query cooldown. When the target dies mid-frame its
// corpse survives in the graveyard for one extra update, then is destroyed.
// A resting organism skips sensing while its cooldown ticks down, so by the
// time it can sense again the cooldown has expired and the stale pointer is
// overwritten without ever being dereferenced. This test drives that exact
// scenario for each cache. Lives outside the anonymous namespace because it
// is a friend of Ecosystem and needs access to the organism vectors.
void testCachedTargetsImpl() {
	std::cout << "-- Cached sensed targets --\n";
	namespace cfg = EcosystemConfig;
	constexpr float DT = 1.0f / 60.0f;

	Ecosystem eco(800.0f, 800.0f, 2024u);
	eco.populate(150, 40, 300);
	eco.update(DT); // builds the spatial grids the sense* queries read

	// sense() performs (or hits) the cache; cached() reads the stored
	// pointer; cooldown() reports ticks until the next re-query; kill()
	// removes the target. Returns early when no live target is cached.
	auto checkStaleCache = [&](const char* label, Organism& org, auto&& sense,
			auto&& cached, auto&& cooldown, auto&& kill) {
		auto* target = sense();
		check(target != nullptr, label);
		if (target == nullptr) {
			return;
		}
		check(cached() == target, std::string(label) + " sensed target stored");
		check(cooldown() > 0, std::string(label) + " re-query cooldown armed");
		kill(target);
		// Force resting: it skips sensing entirely while stamina regenerates
		// far slower than the cooldown ticks down.
		for (int i = 0; i < 400 && !org.isResting(); ++i) {
			org.updateStamina(1.0f, Effort::Flee);
		}
		check(org.isResting(), std::string(label) + " organism resting");
		for (int i = 0; i < 12; ++i) {
			eco.update(DT);
		}
		check(cooldown() == 0, std::string(label) + " cooldown expires while resting");
		check(org.isResting(), std::string(label) + " still resting after corpse cleanup");
		auto* after = sense();
		check(after != target, std::string(label) + " destroyed target never re-sensed");
		check(after == nullptr || after->isAlive(), std::string(label) + " re-sensed target is live");
		check(cached() == after, std::string(label) + " stale pointer overwritten");
	};

	// --- prey -> predator threat cache ---
	Prey* threatPrey = nullptr;
	for (auto& p : eco.prey) {
		if (p->isResting()) {
			continue;
		}
		if (eco.senseThreat(*p) != nullptr) {
			threatPrey = p.get();
			break;
		}
	}
	check(threatPrey != nullptr, "cache: found prey with a predator threat");
	if (threatPrey != nullptr) {
		checkStaleCache("threat:", *threatPrey,
			[&] { return eco.senseThreat(*threatPrey); },
			[&] { return threatPrey->getThreat(); },
			[&] { return threatPrey->getThreatCooldown(); },
			[](Predator* t) { t->die(); });
	}

	// --- predator -> prey quarry cache ---
	Predator* quarryPred = nullptr;
	for (auto& p : eco.predators) {
		if (p->isResting()) {
			continue;
		}
		if (eco.senseQuarry(*p) != nullptr) {
			quarryPred = p.get();
			break;
		}
	}
	check(quarryPred != nullptr, "cache: found predator with sensed prey");
	if (quarryPred != nullptr) {
		checkStaleCache("quarry:", *quarryPred,
			[&] { return eco.senseQuarry(*quarryPred); },
			[&] { return quarryPred->getQuarry(); },
			[&] { return quarryPred->getQuarryCooldown(); },
			[](Prey* t) { t->die(); });
	}

	// --- prey -> vegetation food cache ---
	Prey* foodPrey = nullptr;
	for (auto& p : eco.prey) {
		if (p->isResting()) {
			continue;
		}
		if (eco.senseFood(*p) != nullptr) {
			foodPrey = p.get();
			break;
		}
	}
	check(foodPrey != nullptr, "cache: found prey with sensed vegetation");
	if (foodPrey != nullptr) {
		checkStaleCache("food:", *foodPrey,
			[&] { return eco.senseFood(*foodPrey); },
			[&] { return foodPrey->getFood(); },
			[&] { return foodPrey->getFoodCooldown(); },
			[](Vegetation* v) { v->consume(1.0e9f); });
	}
}

int runAll() {
	std::cout << "=== Ecosystem self-test ===\n";
	testSpatialGrid();
	testGridMovementAndRemoval();
	testCachedTargetsImpl();
	testTerrain();
	testInheritance();
	testMutation();
	testDeterminism();
	testStatsSane();
	testAdultAgeGate();
	testPlantCellCap();
	testTerrainComponents();
	testReachabilitySensing();
	std::cout << "===========================\n";
	if (g_failures == 0) {
		std::cout << "SELFTEST PASSED\n";
		return 0;
	}
	std::cout << "SELFTEST FAILED (" << g_failures << " failure(s))\n";
	return 1;
}

} // namespace SelfTest
