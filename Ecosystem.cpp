#include <SFML/Graphics.hpp>
#include "Ecosystem.h"
#include "EcosystemStats.h"
#include "Prey.h"
#include "Predator.h"
#include "Organism.h"
#include "Vegetation.h"
#include "EcosystemConfig.h"
#include "chrono_timer.h"

#include <random>
#include <algorithm>
#include <cmath>

namespace {
// Shortest signed offset from `from` to `to` on a torus of the given extent.
// Used for steering and proximity checks so organisms behave consistently
// with the wraparound world boundaries and the spatial grids.
sf::Vector2f toroidalDelta(sf::Vector2f from, sf::Vector2f to, float w, float h) {
	float dx = to.x - from.x;
	if (dx > w * 0.5f) dx -= w;
	else if (dx < -w * 0.5f) dx += w;
	float dy = to.y - from.y;
	if (dy > h * 0.5f) dy -= h;
	else if (dy < -h * 0.5f) dy += h;
	return sf::Vector2f(dx, dy);
}

float squared(float v) {
	return v * v;
}

void accumulateTraitVariance(const Genome& g, const Genome& mean, GenomeTraitStats& var) {
	var.speed += squared(g.speed - mean.speed);
	var.acceleration += squared(g.acceleration - mean.acceleration);
	var.maxAge += squared(static_cast<float>(g.maxAge) - mean.maxAge);
	var.adultAge += squared(g.adultAge - mean.adultAge);
	var.metabolismRate += squared(g.metabolismRate - mean.metabolismRate);
	var.detectionRange += squared(g.detectionRange - mean.detectionRange);
	var.maxEnergy += squared(g.maxEnergy - mean.maxEnergy);
	var.reproductionRate += squared(g.reproductionRate - mean.reproductionRate);
	var.reproductionThreshold += squared(g.reproductionThreshold - mean.reproductionThreshold);
	var.feedingRate += squared(g.feedingRate - mean.feedingRate);
	var.huntingSuccessRate += squared(g.huntingSuccessRate - mean.huntingSuccessRate);
	var.size += squared(g.size - mean.size);
	var.threatRange += squared(g.threatRange - mean.threatRange);
	var.generation += squared(static_cast<float>(g.generation) - mean.generation);
}

void finalizeTraitStddev(const GenomeTraitStats& var, int count, GenomeTraitStats& out) {
	out = GenomeTraitStats{};
	if (count <= 0) {
		return;
	}
	const float n = static_cast<float>(count);
	out.speed = std::sqrt(var.speed / n);
	out.acceleration = std::sqrt(var.acceleration / n);
	out.maxAge = std::sqrt(var.maxAge / n);
	out.adultAge = std::sqrt(var.adultAge / n);
	out.metabolismRate = std::sqrt(var.metabolismRate / n);
	out.detectionRange = std::sqrt(var.detectionRange / n);
	out.maxEnergy = std::sqrt(var.maxEnergy / n);
	out.reproductionRate = std::sqrt(var.reproductionRate / n);
	out.reproductionThreshold = std::sqrt(var.reproductionThreshold / n);
	out.feedingRate = std::sqrt(var.feedingRate / n);
	out.threatRange = std::sqrt(var.threatRange / n);
	out.huntingSuccessRate = std::sqrt(var.huntingSuccessRate / n);
	out.size = std::sqrt(var.size / n);
	out.generation = std::sqrt(var.generation / n);
}

}

Ecosystem::Ecosystem(float height, float width, unsigned int seed)
	: height(height), width(width), plantGrid(width, height, EcosystemConfig::GRID_CELL_SIZE), preyGrid(width, height, EcosystemConfig::GRID_CELL_SIZE), predatorGrid(width, height, EcosystemConfig::GRID_CELL_SIZE), gen(seed),
	  terrain(width, height, seed) {
	plantCellCounts.assign(terrain.getCellCount(), 0);
}

void Ecosystem::setSeed(unsigned int seed) {
	gen.seed(seed);
}

void Ecosystem::populate(int preyNum, int predatorNum, int vegetationNum) {
	prey.clear();
	predators.clear();
	plants.clear();
	stats = EcosystemStats{};
	plantReproPhase = 0;
	std::fill(plantCellCounts.begin(), plantCellCounts.end(), 0);

	// Pre-size the population vectors and per-frame buffers so they don't
	// reallocate while filling or during the first updates.
	prey.reserve(preyNum);
	predators.reserve(predatorNum);
	plants.reserve(vegetationNum);

	std::uniform_real_distribution<float> posXDist(0.0f, width);
	std::uniform_real_distribution<float> posYDist(0.0f, height);

	namespace cfg = EcosystemConfig;
	for (int i = 0; i < preyNum; ++i) {
		float x = posXDist(gen);
		float y = posYDist(gen);
		while (!terrain.isPassable(sf::Vector2f(x, y))) {
			x = posXDist(gen);
			y = posYDist(gen);
		}
		sf::Vector2f position(x, y);
		prey.push_back(std::make_unique<Prey>(position, cfg::PREY_INIT_ENERGY, Genome::createRandomPrey(gen), gen));
	}
	for (int i = 0; i < predatorNum; ++i) {
		float x = posXDist(gen);
		float y = posYDist(gen);
		while (!terrain.isPassable(sf::Vector2f(x, y))) {
			x = posXDist(gen);
			y = posYDist(gen);
		}
		sf::Vector2f position(x, y);
		predators.push_back(std::make_unique<Predator>(position, cfg::PREDATOR_INIT_ENERGY, Genome::createRandomPredator(gen), gen));
	}

	for (int i = 0; i < vegetationNum; ++i) {
		float x = posXDist(gen);
		float y = posYDist(gen);
		while (!terrain.isPassable(sf::Vector2f(x, y))) {
			x = posXDist(gen);
			y = posYDist(gen);
		}
		int repro_interval = std::uniform_int_distribution<int>(0, cfg::PLANT_REPRO_INTERVAL_TICKS - 1)(gen);
		sf::Vector2f position(x, y);
		++plantCellCounts[terrain.getCellIndex(position)];
		Vegetation* plant = new Vegetation(position, cfg::PLANT_INIT_ENERGY, cfg::PLANT_MAX_ENERGY, cfg::PLANT_REGEN_RATE, cfg::PLANT_REPRO_RATE, cfg::PLANT_REPRO_THRESHOLD, repro_interval);
		plants.push_back(std::unique_ptr<Vegetation>(plant));
	}
	stats.vegetationCount = vegetationNum;
	stats.preyCount = preyNum;
	stats.predatorCount = predatorNum;

}

void Ecosystem::moveWithTerrain(Organism& organism, sf::Vector2f direction, float deltaTime) {
	// Velocity persists across ticks: accelerate toward the desired velocity
	// (direction * top speed) at the genome's constant acceleration rate.
	const sf::Vector2f desired = direction * organism.getGenome().speed;
	sf::Vector2f v = organism.getVelocity();
	sf::Vector2f dv = desired - v;
	const float maxDv = organism.getGenome().acceleration * deltaTime;
	const float maxDvSq = maxDv * maxDv;
	const float dvLenSq = dv.x * dv.x + dv.y * dv.y;
	if (dvLenSq > maxDvSq) {
		// sqrt only on frames where the velocity change actually clamps.
		dv *= maxDv / std::sqrt(dvLenSq);
	}
	v += dv;

	// Terrain passability is checked on the integrated delta; the lookup is
	// toroidal, so destinations past the world edge still resolve to a cell.
	const sf::Vector2f pos = organism.getPosition();
	const sf::Vector2f delta = v * deltaTime;
	const sf::Vector2f dest = pos + delta;
	sf::Vector2f applied(0.0f, 0.0f);
	if (terrain.isPassable(dest)) {
		applied = delta;
	}
	else {
		// Slide along whichever single axis stays on passable ground.
		const sf::Vector2f slideX = pos + sf::Vector2f(delta.x, 0.0f);
		if (terrain.isPassable(slideX)) {
			applied = sf::Vector2f(delta.x, 0.0f);
		}
		else {
			const sf::Vector2f slideY = pos + sf::Vector2f(0.0f, delta.y);
			if (terrain.isPassable(slideY)) {
				applied = sf::Vector2f(0.0f, delta.y);
			}
		}
	}
	organism.setPosition(pos + applied);
	// Velocity reports actual displacement so threat sensing reads truthful
	// motion (zero when blocked, single-axis when sliding).
	organism.setVelocity(deltaTime > 0.0f ? applied / deltaTime : sf::Vector2f(0.0f, 0.0f));
}


void Ecosystem::handleBoundaries() {
	ScopedTimer timer("handleBoundaries");
	auto wrap = [this](auto& organism) {
		sf::Vector2f pos = organism->getPosition();
		if (pos.x >= 0.0f && pos.x < width && pos.y >= 0.0f && pos.y < height) {
			return;
		}
		float wrappedX = std::fmod(pos.x, width);
		if (wrappedX < 0) wrappedX += width;
		float wrappedY = std::fmod(pos.y, height);
		if (wrappedY < 0) wrappedY += height;
		if (wrappedX != pos.x || wrappedY != pos.y) {
			organism->setPosition(sf::Vector2f(wrappedX, wrappedY));
		}
	};
	for (auto& p : prey) wrap(p);
	for (auto& p : predators) wrap(p);
}

void Ecosystem::update(float deltaTime) {
	ScopedTimer totalTimer("update.total");
	// Reset last frame's buffers. clear() keeps capacity, so these vectors
	// are reused instead of allocating fresh storage every update.
	toReproducePrey.clear();
	toReproducePredators.clear();

	// Rebuild the spatial grids the prey loop senses against, before any
	// organism moves. preyGrid is rebuilt separately after the prey loop,
	// once prey positions are final for this frame.
	// Newborns/deaths from this frame won't appear in the grids until next frame.
	// The grids filter out dead objects themselves, so no intermediate
	// "alive" lists are needed.
	{
		ScopedTimer timer("update.rebuildGrids");
		plantGrid.rebuildGrid(plants);
		predatorGrid.rebuildGrid(predators);
	}

	// One distribution reused by both organism loops instead of constructing
	// a fresh one per organism per tick.
	std::uniform_real_distribution<float> unitDist(0.0f, 1.0f);
	{
	ScopedTimer timer("update.preyLoop");
	for (auto& p : prey) {
		if (!p->isAlive()) {
			continue;
		}
		const Genome& genome = p->getGenome();
		p->metabolize(deltaTime);
		p->updateAge(deltaTime);
		if (!p->isAlive() || p->getEnergy() <= 0.1f) {
			p->die();
			continue;
		}
		p->updateThreatCooldown();
		p->updateFoodCooldown();
		updatePreyBehavior(*p, deltaTime);

		if (p->getAge() >= genome.adultAge && p->getEnergy() > genome.reproductionThreshold) {
			if (unitDist(gen) < genome.reproductionRate * deltaTime) {
				toReproducePrey.push_back(p.get());
			}
		}
	}
	}
	// Prey moved this frame, so rebuild preyGrid before predators sense
	// quarry: otherwise a prey that crossed a cell boundary could be missed.
	{
		ScopedTimer timer("update.rebuildPreyGrid");
		preyGrid.rebuildGrid(prey);
	}
	{
	ScopedTimer timer("update.predatorLoop");
	for (auto& p : predators) {
		if (!p->isAlive()) {
			continue;
		}
		const Genome& genome = p->getGenome();
		p->metabolize(deltaTime);
		p->updateAge(deltaTime);
		if (!p->isAlive() || p->getEnergy() <= 0.1f) {
			p->die();
			continue;
		}
		p->updateQuarryCooldown();
		updatePredatorBehavior(*p, deltaTime);

		if (p->getAge() >= genome.adultAge && p->getEnergy() > genome.reproductionThreshold) {
			if (unitDist(gen) < genome.reproductionRate * deltaTime) {
				toReproducePredators.push_back(p.get());
			}
		}
	}
	}
	{
	ScopedTimer timer("update.reproduce");
	for (auto* p : toReproducePrey) {
		// The organism may have been killed later this frame (e.g. eaten).
		if (p->isAlive()) {
			reproduce(*p);
		}
	}
	for (auto* p : toReproducePredators) {
		if (p->isAlive()) {
			reproduce(*p);
		}
	}
	}
	{
	ScopedTimer timer("update.cleanup");
	// Destroy last frame's corpses. Cached target pointers were all
	// re-validated during this frame's organism loop, so nothing can
	// still reference them.
	graveyard.clear();
	plantGraveyard.clear();

	int deaths = 0;
	int preyDeaths = 0;
	int predatorDeaths = 0;
	auto retireDead = [&](auto& vec, auto& grave, int& typeDeaths) {
		std::size_t w = 0;
		for (std::size_t r = 0; r < vec.size(); ++r) {
			if (vec[r]->isAlive()) {
				if (w != r) vec[w] = std::move(vec[r]);
				++w;
			}
			else {
				grave.push_back(std::move(vec[r]));
				++deaths;
				++typeDeaths;
			}
		}
		vec.resize(w);
	};
	retireDead(prey, graveyard, preyDeaths);
	retireDead(predators, graveyard, predatorDeaths);
	stats.deaths += deaths;
	stats.preyCount -= preyDeaths;
	stats.predatorCount -= predatorDeaths;

	std::size_t plantW = 0;
	for (std::size_t r = 0; r < plants.size(); ++r) {
		if (plants[r]->getEnergy() > 0.0f) {
			if (plantW != r) plants[plantW] = std::move(plants[r]);
			++plantW;
		}
		else {
			plantGraveyard.push_back(std::move(plants[r]));
		}
	}
	plants.resize(plantW);
	for (auto& plant : plants) {
		plant->regenerate(deltaTime);
	}
	}
	// Rebuild per-terrain-cell plant counts after deaths/regeneration and
	// before budding/spontaneous spawning so the cell cap sees this frame's
	// surviving plants. Mid-frame additions increment the counts manually.
	std::fill(plantCellCounts.begin(), plantCellCounts.end(), 0);
	for (const auto& plant : plants) {
		++plantCellCounts[terrain.getCellIndex(plant->getPosition())];
	}
	// Each plant buds on its own phase slot, so budding rolls spread across
	// every tick. deltaTime is scaled by the interval: a plant is checked
	// once per PLANT_REPRO_INTERVAL_TICKS ticks, so the per-check probability
	// must cover that whole window to keep the expected budding rate unchanged.
	plantSpawning(deltaTime * EcosystemConfig::PLANT_REPRO_INTERVAL_TICKS);
	plantReproPhase = (plantReproPhase + 1) % EcosystemConfig::PLANT_REPRO_INTERVAL_TICKS;
	spontaneousSpawning(deltaTime);
	handleBoundaries();
	stats.vegetationCount = static_cast<int>(plants.size());
}

void Ecosystem::updatePreyBehavior(Prey& p, float deltaTime) {
	if (p.isResting()) {
		// Resting organisms skip sensing entirely: no grid queries, no
		// movement, just stamina regen until the resume threshold.
		p.updateStamina(deltaTime, Effort::Rest);
		p.setVelocity(sf::Vector2f(0.0f, 0.0f));
		p.setMovingToFood(false);
		return;
	}
	Predator* closestPredator = senseThreat(p);
	if (closestPredator) {
		p.updateStamina(deltaTime, Effort::Flee);
		if (p.isResting()) {
			// Exhausted: hold position and regenerate instead of fleeing.
			p.setVelocity(sf::Vector2f(0.0f, 0.0f));
			return;
		}
		// Prey runs away from predators
		sf::Vector2f direction = toroidalDelta(closestPredator->getPosition(), p.getPosition(), width, height);
		const float fleeLength = std::sqrt(direction.x * direction.x + direction.y * direction.y);
		if (fleeLength > 0.0f) {
			direction /= fleeLength;
		}
		moveWithTerrain(p, direction, deltaTime);
		return;
	}
	Vegetation* closestPlant = senseFood(p);
	p.updateStamina(deltaTime, closestPlant ? Effort::TargetFood : Effort::Wander);
	if (closestPlant) {
		sf::Vector2f target_pos = closestPlant->getPosition();
		sf::Vector2f offset = toroidalDelta(p.getPosition(), target_pos, width, height);
		const float distSquared = offset.x * offset.x + offset.y * offset.y;
		if (distSquared <= 1.0f) {
			handlePreyVegetationInteraction(p, *closestPlant);
			return;
		}
		if (p.isResting()) {
			p.setVelocity(sf::Vector2f(0.0f, 0.0f));
			p.setMovingToFood(false);
		}
		else {
			sf::Vector2f direction = offset;
			const float length = std::sqrt(distSquared);
			if (length > 0.0f) {
				direction /= length;
			}
			moveWithTerrain(p, direction, deltaTime);
			p.setMovingToFood(true);
		}
	}
	else {
		if (p.isResting()) {
			p.setVelocity(sf::Vector2f(0.0f, 0.0f));
		}
		else {
			// No food found, move randomly
			// TODO: only change direction (randomly) after a specific interval
			if (p.getDirectionChangeTimer() <= 0.0f) {
				p.setDirection();
				p.resetDirectionChangeTimer();
			}
			else {
				p.updateDirectionChangeTimer(deltaTime);
			}
			moveWithTerrain(p, p.getDirection(), deltaTime);
		}
		p.setMovingToFood(false);
	}
}

void Ecosystem::updatePredatorBehavior(Predator& p, float deltaTime) {
	if (p.isResting()) {
		p.updateStamina(deltaTime, Effort::Rest);
		p.setVelocity(sf::Vector2f(0.0f, 0.0f));
		p.setMovingToFood(false);
		return;
	}
	Prey* closestPrey = senseQuarry(p);
	p.updateStamina(deltaTime, closestPrey ? Effort::Flee : Effort::Wander);
	if (closestPrey) {
		sf::Vector2f target_pos = closestPrey->getPosition();
		sf::Vector2f offset = toroidalDelta(p.getPosition(), target_pos, width, height);
		const float distSquared = offset.x * offset.x + offset.y * offset.y;
		if (distSquared <= 1.0f) {
			handlePredatorPreyInteraction(p, *closestPrey);
			return;
		}
		if (p.isResting()) {
			p.setVelocity(sf::Vector2f(0.0f, 0.0f));
			p.setMovingToFood(false);
		}
		else {
			sf::Vector2f direction = offset;
			const float length = std::sqrt(distSquared);
			if (length > 0.0f) {
				direction /= length;
			}
			moveWithTerrain(p, direction, deltaTime);
			p.setMovingToFood(true);
		}
	}
	else {
		if (p.isResting()) {
			p.setVelocity(sf::Vector2f(0.0f, 0.0f));
		}
		else {
			// No prey found, move randomly
			if (p.getDirectionChangeTimer() <= 0.0f) {
				p.setDirection();
				p.resetDirectionChangeTimer();
			}
			else {
				p.updateDirectionChangeTimer(deltaTime);
			}
			moveWithTerrain(p, p.getDirection(), deltaTime);
		}
		p.setMovingToFood(false);
	}
}

Predator* Ecosystem::senseThreat(Prey& prey) {
#ifdef ECOSYSTEM_PROFILE
	ScopedTimer timer("senseThreat");
#endif
	if (prey.getThreatCooldown() > 0) {
		Predator* cached = prey.getThreat();
		if (cached == nullptr || cached->isAlive()) {
			return cached;
		}
	}
	Predator* nearest = predatorGrid.nearest(prey.getPosition(), prey.getGenome().threatRange,
		[this, &prey](const Predator* p) {
			return terrain.isReachable(prey.getPosition(), p->getPosition());
		});
	prey.setThreat(nearest);
	prey.setThreatCooldown(prey.getSenseInterval());
	return nearest;
}

Vegetation* Ecosystem::senseFood(Prey& prey) {
#ifdef ECOSYSTEM_PROFILE
	ScopedTimer timer("senseFood");
#endif
	if (prey.getFoodCooldown() > 0) {
		Vegetation* cached = prey.getFood();
		if (cached == nullptr || cached->getEnergy() > 0.0f) {
			return cached;
		}
	}
	Vegetation* nearest = plantGrid.nearest(prey.getPosition(), prey.getGenome().detectionRange,
		[this, &prey](const Vegetation* v) {
			return terrain.isReachable(prey.getPosition(), v->getPosition());
		});
	prey.setFood(nearest);
	prey.setFoodCooldown(prey.getSenseInterval());
	return nearest;
}

Prey* Ecosystem::senseQuarry(Predator& predator) {
#ifdef ECOSYSTEM_PROFILE
	ScopedTimer timer("senseQuarry");
#endif
	if (predator.getQuarryCooldown() > 0) {
		Prey* cached = predator.getQuarry();
		if (cached == nullptr || cached->isAlive()) {
			return cached;
		}
	}
	Prey* nearest = preyGrid.nearest(predator.getPosition(), predator.getGenome().detectionRange,
		[this, &predator](const Prey* p) {
			return terrain.isReachable(predator.getPosition(), p->getPosition());
		});
	predator.setQuarry(nearest);
	predator.setQuarryCooldown(predator.getSenseInterval());
	return nearest;
}

void Ecosystem::handlePreyVegetationInteraction(Prey& prey, Vegetation& vegetation) {
#ifdef ECOSYSTEM_PROFILE
	ScopedTimer timer("handlePreyVegetationInteraction");
#endif
	// feedingRate can exceed 1.0 through mutation; cap the gain at the
	// plant's stored energy so a bite can never create energy.
	const float plantEnergy = vegetation.getEnergy();
	prey.gainEnergy(std::min(plantEnergy * prey.getGenome().feedingRate, plantEnergy));
	vegetation.consume(plantEnergy);
}

void Ecosystem::handlePredatorPreyInteraction(Predator& predator, Prey& prey) {
#ifdef ECOSYSTEM_PROFILE
	ScopedTimer timer("handlePredatorPreyInteraction");
#endif
	std::bernoulli_distribution successDist(predator.getHuntingSuccessRate());
	if (successDist(gen)) {
		// Same cap as above: a mutated feedingRate > 1 must not multiply energy.
		const float preyEnergy = prey.getEnergy();
		predator.gainEnergy(std::min(preyEnergy * predator.getGenome().feedingRate, preyEnergy));
		prey.die();
	}
}

void Ecosystem::reproduce(Prey& organism) {
#ifdef ECOSYSTEM_PROFILE
	ScopedTimer timer("reproduce.prey");
#endif
	sf::Vector2f position = organism.getPosition();
	// Offspring start with a fixed energy budget and the parent pays the
	// same amount, keeping the energy economy balanced. The parent must
	// afford the cost: otherwise consumeEnergy would kill it while the
	// child still spawned, creating energy from nothing.
	if (prey.size() >= EcosystemConfig::PREY_MAX_COUNT ||
		organism.getEnergy() <= EcosystemConfig::PREY_CHILD_ENERGY) {
		return;
	}
	if (organism.getAge() < organism.getGenome().adultAge) {
		return;
	}
	std::uniform_real_distribution<float> offsetDist(
		-EcosystemConfig::PREY_SPAWN_RADIUS, EcosystemConfig::PREY_SPAWN_RADIUS);
	sf::Vector2f spawnOffset(offsetDist(gen), offsetDist(gen));
	// Offspring can't materialize inside water/impassable cells. Check before
	// the parent pays, so a blocked birth doesn't destroy energy.
	if (!terrain.isPassable(position + spawnOffset)) {
		return;
	}
	organism.consumeEnergy(EcosystemConfig::PREY_CHILD_ENERGY);
	const Genome newGenome = organism.getGenome().mutate(gen);
	prey.push_back(std::make_unique<Prey>(position + spawnOffset, EcosystemConfig::PREY_CHILD_ENERGY, newGenome, gen));
	stats.preyCount++;
	stats.births++;
}

void Ecosystem::reproduce(Predator& organism) {
#ifdef ECOSYSTEM_PROFILE
	ScopedTimer timer("reproduce.predator");
#endif
	sf::Vector2f position = organism.getPosition();
	// Offspring start with a fixed energy budget and the parent pays the
	// same amount, keeping the energy economy balanced. See reproduce(Prey&)
	// for why the affordability check matters.
	if (predators.size() >= EcosystemConfig::PREDATOR_MAX_COUNT ||
		organism.getEnergy() <= EcosystemConfig::PREDATOR_CHILD_ENERGY) {
		return;
	}
	if (organism.getAge() < organism.getGenome().adultAge) {
		return;
	}
	std::uniform_real_distribution<float> offsetDist(
		-EcosystemConfig::PREDATOR_SPAWN_RADIUS, EcosystemConfig::PREDATOR_SPAWN_RADIUS);
	sf::Vector2f spawnOffset(offsetDist(gen), offsetDist(gen));
	if (!terrain.isPassable(position + spawnOffset)) {
		return;
	}
	organism.consumeEnergy(EcosystemConfig::PREDATOR_CHILD_ENERGY);
	const Genome newGenome = organism.getGenome().mutate(gen);
	predators.push_back(std::make_unique<Predator>(position + spawnOffset, EcosystemConfig::PREDATOR_CHILD_ENERGY, newGenome, gen));
	stats.predatorCount++;
	stats.births++;
}

void Ecosystem::reproduce(Vegetation& plant) {
#ifdef ECOSYSTEM_PROFILE
	ScopedTimer timer("reproduce.plant");
#endif
	namespace cfg = EcosystemConfig;
	if (plants.size() >= cfg::PLANT_MAX_COUNT ||
		plant.getAge() < cfg::PLANT_ADULT_AGE ||
		plant.getEnergy() <= plant.getReproductionThreshold()) {
		return;
	}
	const float repThreshold = plant.getReproductionThreshold();
	sf::Vector2f position = plant.getPosition();
	std::uniform_real_distribution<float> offsetDist(-cfg::PLANT_SPAWN_RADIUS, cfg::PLANT_SPAWN_RADIUS);
	sf::Vector2f newPosition = position + sf::Vector2f(offsetDist(gen), offsetDist(gen));
	if (newPosition.x < 0.0f) newPosition.x += width;
	else if (newPosition.x > width) newPosition.x -= width;
	if (newPosition.y < 0.0f) newPosition.y += height;
	else if (newPosition.y > height) newPosition.y -= height;
	// Buds can't root in water/impassable cells; check before the parent pays.
	if (!terrain.isPassable(newPosition)) {
		return;
	}
	// The child-cell check in reproduce() is the authoritative gate; the
	// bud offset (PLANT_SPAWN_RADIUS) can cross a cell boundary, so the
	// parent's cell is only an approximation and is not checked here.
	if (plantCellCounts[terrain.getCellIndex(newPosition)] >= cfg::PLANT_MAX_PER_CELL) {
		return;
	}
	plant.consume(repThreshold);
	int repro_interval = std::uniform_int_distribution<int>(0, cfg::PLANT_REPRO_INTERVAL_TICKS - 1)(gen);
	plants.push_back(std::make_unique<Vegetation>(newPosition, cfg::PLANT_CHILD_ENERGY, plant.getMaxEnergy(), plant.getRegenRate(), plant.getReproductionRate(), repThreshold, repro_interval));
	++plantCellCounts[terrain.getCellIndex(newPosition)];
}

void Ecosystem::plantSpawning(float deltaTime) {
	ScopedTimer timer("plantSpawning");
	namespace cfg = EcosystemConfig;
	const std::size_t originalPlantCount = plants.size();
	std::uniform_real_distribution<float> unit(0.0f, 1.0f);
	for (std::size_t i = 0; i < originalPlantCount && plants.size() < cfg::PLANT_MAX_COUNT; ++i) {
		const auto& plant = plants[i];
		// Only plants whose phase slot matches this tick are eligible;
		// each is checked once per PLANT_REPRO_INTERVAL_TICKS ticks.
		if (plant->getReproductionIntervalTicks() != plantReproPhase) {
			continue;
		}
		if (plant->getAge() < cfg::PLANT_ADULT_AGE) {
			continue;
		}
		float repThreshold = plant->getReproductionThreshold();
		if (plant->getEnergy() > repThreshold) {
			if (unit(gen) < plant->getReproductionRate() * deltaTime * terrain.GetEnergyBonus(terrain.GetTerrainType(plant->getPosition()))) {
				reproduce(*plant);
			}
		}
	}
}

void Ecosystem::spontaneousSpawning(float deltaTime) {
	ScopedTimer timer("spontaneousSpawning");
	namespace cfg = EcosystemConfig;
	std::uniform_real_distribution<float> unit(0.0f, 1.0f);
	std::uniform_real_distribution<float> posX(0.0f, width);
	std::uniform_real_distribution<float> posY(0.0f, height);
	float plantX = posX(gen);
	float plantY = posY(gen);
	while (!terrain.isPassable(sf::Vector2f(plantX, plantY))) {
		plantX = posX(gen);
		plantY = posY(gen);
	}

	if (unit(gen) < cfg::SPAWN_PLANT_RATE * deltaTime && plants.size() < cfg::PLANT_MAX_COUNT &&
		plantCellCounts[terrain.getCellIndex(sf::Vector2f(plantX, plantY))] < cfg::PLANT_MAX_PER_CELL) {
		int repro_interval = std::uniform_int_distribution<int>(0, cfg::PLANT_REPRO_INTERVAL_TICKS - 1)(gen);
		plants.push_back(std::make_unique<Vegetation>(sf::Vector2f(plantX, plantY),
			cfg::PLANT_INIT_ENERGY, cfg::PLANT_MAX_ENERGY, cfg::PLANT_REGEN_RATE,
			cfg::PLANT_REPRO_RATE, cfg::PLANT_REPRO_THRESHOLD, repro_interval));
		stats.vegetationCount++;
		++plantCellCounts[terrain.getCellIndex(sf::Vector2f(plantX, plantY))];
	}

	float preyX = posX(gen);
	float preyY = posY(gen);
	while (!terrain.isPassable(sf::Vector2f(preyX, preyY))) {
		preyX = posX(gen);
		preyY = posY(gen);
	}
	if (unit(gen) < cfg::SPAWN_PREY_RATE * deltaTime && prey.size() < cfg::PREY_MAX_COUNT) {
		prey.push_back(std::make_unique<Prey>(sf::Vector2f(preyX, preyY),
			cfg::PREY_INIT_ENERGY, Genome::createRandomPrey(gen), gen));
		stats.preyCount++;
		stats.births++;
	}

	float predatorX = posX(gen);
	float predatorY = posY(gen);
	while (!terrain.isPassable(sf::Vector2f(predatorX, predatorY))) {
		predatorX = posX(gen);
		predatorY = posY(gen);
	}
	if (unit(gen) < cfg::SPAWN_PREDATOR_RATE * deltaTime && predators.size() < cfg::PREDATOR_MAX_COUNT) {
		predators.push_back(std::make_unique<Predator>(sf::Vector2f(predatorX, predatorY),
			cfg::PREDATOR_INIT_ENERGY, Genome::createRandomPredator(gen), gen));
		stats.predatorCount++;
		stats.births++;
	}
}

const EcosystemStats& Ecosystem::getStats() const {
	return stats;
}

void Ecosystem::calculateAvgs() {
	ScopedTimer timer("calculateAvgs");
	stats.avgPreyEnergy = 0.0f;
	stats.avgPredatorEnergy = 0.0f;
	Genome preySum{};
	Genome predatorSum{};
	int preyCount = 0;
	int predatorCount = 0;
	for (const auto& p : prey) {
		stats.avgPreyEnergy += p->getEnergy();
		const Genome& genome = p->getGenome();
		preySum.speed+= genome.speed;
		preySum.acceleration += genome.acceleration;
		preySum.maxAge += genome.maxAge;
		preySum.adultAge += genome.adultAge;
		preySum.metabolismRate += genome.metabolismRate;
		preySum.detectionRange += genome.detectionRange;
		preySum.maxEnergy += genome.maxEnergy;
		preySum.reproductionRate += genome.reproductionRate;
		preySum.reproductionThreshold += genome.reproductionThreshold;
		preySum.feedingRate += genome.feedingRate;
		preySum.threatRange += genome.threatRange;
		preySum.generation += genome.generation;
		preySum.size += genome.size;
		++preyCount;
	}
	for (const auto& p : predators) {
		stats.avgPredatorEnergy += p->getEnergy();
		const Genome& genome = p->getGenome();
		predatorSum.speed+= genome.speed;
		predatorSum.acceleration += genome.acceleration;
		predatorSum.threatRange += genome.threatRange;
		predatorSum.maxAge += genome.maxAge;
		predatorSum.adultAge += genome.adultAge;
		predatorSum.metabolismRate += genome.metabolismRate;
		predatorSum.detectionRange += genome.detectionRange;
		predatorSum.maxEnergy += genome.maxEnergy;
		predatorSum.reproductionRate += genome.reproductionRate;
		predatorSum.reproductionThreshold += genome.reproductionThreshold;
		predatorSum.feedingRate += genome.feedingRate;
		predatorSum.huntingSuccessRate += genome.huntingSuccessRate;
		predatorSum.generation += genome.generation;
		predatorSum.size += genome.size;
		++predatorCount;
	}
	if (preyCount > 0) {
		stats.avgPreyEnergy /= preyCount;
		stats.avgPreyGenome.speed = preySum.speed / preyCount;
		stats.avgPreyGenome.acceleration = preySum.acceleration / preyCount;
		stats.avgPreyGenome.maxAge = static_cast<int>(std::lround(static_cast<float>(preySum.maxAge) / preyCount));
		stats.avgPreyGenome.adultAge = preySum.adultAge / preyCount;
		stats.avgPreyGenome.metabolismRate = preySum.metabolismRate / preyCount;
		stats.avgPreyGenome.detectionRange = preySum.detectionRange / preyCount;
		stats.avgPreyGenome.maxEnergy = preySum.maxEnergy / preyCount;
		stats.avgPreyGenome.reproductionRate = preySum.reproductionRate / preyCount;
		stats.avgPreyGenome.reproductionThreshold = preySum.reproductionThreshold / preyCount;
		stats.avgPreyGenome.feedingRate = preySum.feedingRate / preyCount;
		stats.avgPreyGenome.threatRange = preySum.threatRange / preyCount;
		stats.avgPreyGenome.generation = static_cast<int>(std::lround(static_cast<float>(preySum.generation) / preyCount));
		stats.avgPreyGenome.size = preySum.size / preyCount;
	}
	else {
		stats.avgPreyGenome = Genome();
	}
	if (predatorCount > 0) {
		stats.avgPredatorEnergy /= predatorCount;
		stats.avgPredatorGenome.speed = predatorSum.speed / predatorCount;
		stats.avgPredatorGenome.acceleration = predatorSum.acceleration / predatorCount;
		stats.avgPredatorGenome.threatRange = predatorSum.threatRange / predatorCount;
		stats.avgPredatorGenome.maxAge = static_cast<int>(std::lround(static_cast<float>(predatorSum.maxAge) / predatorCount));
		stats.avgPredatorGenome.adultAge = predatorSum.adultAge / predatorCount;
		stats.avgPredatorGenome.metabolismRate = predatorSum.metabolismRate / predatorCount;
		stats.avgPredatorGenome.detectionRange = predatorSum.detectionRange / predatorCount;
		stats.avgPredatorGenome.maxEnergy = predatorSum.maxEnergy / predatorCount;
		stats.avgPredatorGenome.reproductionRate = predatorSum.reproductionRate / predatorCount;
		stats.avgPredatorGenome.reproductionThreshold = predatorSum.reproductionThreshold / predatorCount;
		stats.avgPredatorGenome.feedingRate = predatorSum.feedingRate / predatorCount;
		stats.avgPredatorGenome.huntingSuccessRate = predatorSum.huntingSuccessRate / predatorCount;
		stats.avgPredatorGenome.generation = static_cast<int>(std::lround(static_cast<float>(predatorSum.generation) / predatorCount));
		stats.avgPredatorGenome.size = predatorSum.size / predatorCount;
	}
	else {
		stats.avgPredatorGenome = Genome();
	}

	// Second pass: population variance of each trait around the means above.
	GenomeTraitStats preyVar;
	GenomeTraitStats predatorVar;
	for (const auto& p : prey) {
		accumulateTraitVariance(p->getGenome(), stats.avgPreyGenome, preyVar);
	}
	for (const auto& p : predators) {
		accumulateTraitVariance(p->getGenome(), stats.avgPredatorGenome, predatorVar);
	}
	finalizeTraitStddev(preyVar, preyCount, stats.stddevPrey);
	finalizeTraitStddev(predatorVar, predatorCount, stats.stddevPredator);
}

void Ecosystem::getPositions(std::vector<sf::Vector2f>& predatorPositions, std::vector<sf::Vector2f>& preyPositions) const {
	predatorPositions.clear();
	preyPositions.clear();
	predatorPositions.reserve(predators.size());
	preyPositions.reserve(prey.size());
	for (const auto& p : predators) {
		predatorPositions.push_back(p->getPosition());
	}
	for (const auto& p : prey) {
		preyPositions.push_back(p->getPosition());
	}
}

void Ecosystem::getPlantPositions(std::vector<sf::Vector2f>& positions) const {
	positions.clear();
	positions.reserve(plants.size());
	for (const auto& plant : plants) {
		positions.push_back(plant->getPosition());
	}
}

void Ecosystem::getColors(std::vector<sf::Color>& predatorColors, std::vector<sf::Color>& preyColors) const {
	predatorColors.clear();
	preyColors.clear();
	predatorColors.reserve(predators.size());
	preyColors.reserve(prey.size());
	for (const auto& p : predators) {
		predatorColors.push_back(p->getGenome().color);
	}
	for (const auto& p : prey) {
		preyColors.push_back(p->getGenome().color);
	}
}

void Ecosystem::getSize(std::vector<float>& predatorSizes, std::vector<float>& preySizes) const {
	predatorSizes.clear();
	preySizes.clear();
	predatorSizes.reserve(predators.size());
	preySizes.reserve(prey.size());
	for (const auto& p : predators) {
		predatorSizes.push_back(p->getGenome().size);
	}
	for (const auto& p : prey) {
		preySizes.push_back(p->getGenome().size);
	}
}
