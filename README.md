 # Ecosystem Simulation

A 2D predator–prey–vegetation ecosystem simulation written in C++ with SFML. The world is a
toroidal (wrap-around) 800×800 pixel field containing three trophic levels: stationary plants,
herbivorous prey, and carnivorous predators. Every organism lives and dies by an energy budget:
it metabolizes energy over time, gains energy by feeding, and reproduces only when it has
surplus energy to spend.

## Features

- **Predation** — predators detect the nearest prey within their sensing range and chase it;
  a catch succeeds probabilistically based on the predator's hunting success rate. On a
  successful catch the predator gains a fraction of the prey's remaining energy and the prey dies.
- **Feeding** — prey move toward the nearest plant, and when they reach it they consume all of
  its stored energy (scaled by their feeding rate, capped at the plant's energy so a mutated
  `feedingRate > 1` cannot create energy). Drained plants hit zero energy and are removed;
  the plant population is maintained by budding and immigration.
- **Reproduction** — organisms above an energy threshold and at or past their genome `adultAge`
  reproduce stochastically at a per-second rate. The parent pays a fixed child-energy cost and
  the offspring spawn nearby. All three species are capped by carrying-capacity limits.
- **Vegetation regeneration** — plants regenerate energy at a fixed rate up to their maximum.
  Mature plants (`age >= PLANT_ADULT_AGE`) reproduce by budding offspring near the parent while
  above their reproduction threshold. Each plant owns a phase slot in
  `0..PLANT_REPRO_INTERVAL_TICKS-1`, so budding rolls are staggered across ticks instead of
  the whole population rolling in lockstep.
- **Terrain** — the world is overlaid with a `TERRAIN_CELL_SIZE` (40 px) grid of water,
  fertile, normal, and impassable (rocky) cells generated from the seed. Water and rock block
  movement (organisms slide along the blocked axis instead), all spawns and buds are gated to
  passable cells, and a plant's budding probability is scaled by the terrain energy bonus of
  the cell it sits on. The renderer bakes the static map into a single vertex array.
- **Spontaneous immigration** — at low per-second rates, new plants, prey, and predators can
  appear spontaneously at random positions ("seeds" / migrants), capped by each species'
  carrying capacity. This prevents absorbing extinctions and rescues crashing populations.
- **Genome inheritance & mutation** — every organism carries a `Genome` of heritable traits
  (speed, acceleration, max/adult age, metabolism, detection range, prey-only threat
  range, energy budget, reproduction parameters, feeding rate, body size, color,
  generation). Offspring inherit a mutated copy of the parent's genome:
  each trait mutates with probability `GENOME_MUTATION_RATE` via a Gaussian perturbation
  (`GENOME_MUTATION_SIGMA` × trait magnitude) clamped to configured min/max bounds.
  Appearance (color, size) is rendered from the genome, so populations visibly diversify.
- **Inertial movement** — organisms have momentum: velocity persists across ticks and
  accelerates toward the desired heading (`direction × speed`) at the genome's
  `acceleration` trait, so neither prey nor predators can pivot instantly.
- **Stamina & effort** — every organism carries a stamina budget drained by what it is
  doing: fleeing (prey) or chasing (predator) burns the most, traveling to food less,
  wandering least. At zero stamina the organism stops moving and regenerates until a
  resume threshold, making burst behavior unsustainable and creating stop-go rhythm.
- **Evasion** — prey sense predators out to their `threatRange` genome trait (distinct
  from `detectionRange`, which covers food) and flee directly away, taking priority
  over all other behavior (including feeding).
- **Spatial partitioning** — three `SpatialGrid` instances (plants, prey, predators) partition
  the world into cells so "nearest within range" queries only scan a small neighborhood instead
  of every object in the world.
- **Deterministic runs** — a single shared `std::mt19937` generator seeded from
  `SIMULATION_SEED` makes a restart replay the identical simulation.

## Architecture

| Class | Responsibility |
|---|---|
| `Ecosystem` | Owns all populations and the three spatial grids; runs the per-tick update pipeline (sense → move → reproduce → clean up → spawn plants → wrap boundaries) and computes aggregate stats. |
| `Organism` | Base for mobile organisms: position, energy, age, a `Genome` of heritable traits, actual `velocity` (px/s) integrated under constant `acceleration`, stamina/`Effort` state with rest-and-regenerate, random-walk direction, and energy gain/consume helpers. |
| `Prey` | `Organism` subclass that caches a threat pointer and a food pointer plus per-tick cooldowns so it does not re-query the grids every frame. |
| `Predator` | `Organism` subclass that caches a quarry pointer and adds a hunting success probability. |
| `Vegetation` | Stationary "plant" object with its own energy budget, regeneration rate, age, and a reproduction phase slot that staggers budding across ticks. Not an `Organism` — it cannot move or metabolize. |
| `TerrainField` | Static terrain grid (`CellType::WATER/FERTILE/NORMAL/IMPASSABLE`) generated from its own seeded RNG so it never perturbs the simulation stream. Provides `GetTerrainType`, `isPassable`, `GetEnergyBonus`, and `GetTerrainColor`; lookups wrap toroidally like the world. |
| `SpatialGrid<T>` | Uniform grid over the world supporting `rebuildGrid`, `forEachInRadius`, and `nearest(position, maxDistance)`. Dead objects are filtered out during rebuild. |
| `Simulation` | Owns the `Ecosystem` and `DataLogger`; runs a fixed-timestep (60 Hz) accumulator loop with a configurable time scale, pause, and per-second CSV logging of population/energy stats. |
| `Renderer` | SFML draw layer; reads positions from `Simulation` into reusable buffers, draws a pre-baked terrain mesh plus organisms each frame. |
| `EcosystemConfig` | Header-only namespace of `inline constexpr` tuning constants — all simulation parameters live here. |
| `EcosystemStats` / `SimSnapshot` | Plain data structs for population counts, births/deaths, average energies, per-trait genome means (`Genome`), and per-trait genome standard deviations (`GenomeTraitStats`). |
| `Genome` / `GenomeTraitStats` | `Genome` holds an organism's heritable traits; `GenomeTraitStats` holds the population standard deviation of each trait, computed in `Ecosystem::calculateAvgs`. |
| `DataLogger` | Streams `SimSnapshot`s to `simulation_data.csv` next to the executable as they are logged (rows include per-trait mean `*_speed`, … and stddev `*_sd` columns); snapshots are only buffered in memory when no file is open, for `save()` to flush later. |
| `ScopedTimer` (`chrono_timer.h`) | RAII microsecond timer that prints a per-second breakdown of instrumented `Ecosystem::update` phases to stdout. |
| `SelfTest` | `--selftest` checks: `SpatialGrid::nearest` vs brute-force toroidal scan (including dead-object filtering), `TerrainField` dimensions/fractions/wrapping/passability/seed determinism and no-spawn-on-rock, genome `inherit`/`mutate` trait bounds, the `adultAge` reproduction gate, two-run determinism (stats and positions bit-identical), and population/energy accounting bounds. |

## Simulation mechanics

- **Energy** — every organism spends `metabolismRate × deltaTime` energy per tick and dies
  when energy reaches zero or age exceeds its genome `maxAge` trait (bounded by `MAX_AGE`).
  `gainEnergy` clamps at `maxEnergy`; `consumeEnergy` kills the organism at zero.
- **Movement** — `moveWithTerrain` integrates motion in two steps. First, velocity
  accelerates toward the desired velocity (`direction × genome.speed`) at the genome's
  constant `acceleration` trait — velocity persists across ticks, so organisms cannot
  change direction or speed instantly. Second, the resulting displacement is checked
  against the terrain: if the destination is water or impassable rock the organism
  slides along whichever single axis stays on passable ground, and stays in place if
  neither does. Reported `velocity` is the *actual* displacement per tick (zero when
  blocked, single-axis when sliding), which is what predator sensing reads. All
  steering uses *toroidal* deltas, so targets and proximity behave correctly across
  the wrap-around world edges (terrain lookups wrap the same way).
- **Stamina** — each tick an organism reports an `Effort` tier to `updateStamina`:
  `Flee` for prey under threat and predators on a chase, `TargetFood` for prey
  traveling to a plant, `Wander` for random movement. Each tier drains stamina at its
  configured per-second rate (`StaminaParams` in `EcosystemConfig`, per species).
  When stamina reaches zero the organism enters `resting`: it skips sensing and
  movement entirely, regenerates at `regen` per second, and resumes once stamina
  climbs back to `resumeFraction` of max. Resting organisms still metabolize and
  age — and are trivially catchable.
- **Detection** — `senseThreat` / `senseFood` / `senseQuarry` query the spatial grids for the
  nearest object within range. Prey use two distinct genome traits: `threatRange` for
  predator sensing (flee trigger) and `detectionRange` for plant sensing, so a prey can
  smell food before it spots danger (or vice versa). Predator quarry sensing uses
  `detectionRange`. Results are cached on the organism and only re-queried
  on a per-organism interval drawn uniformly from `SENSE_INTERVAL_TICKS..SENSE_INTERVAL_MAX_TICKS`
  (4–8), or immediately if the cached target dies or becomes invalid. Each organism also starts
  with a random cooldown phase, so the population's grid queries are spread across ticks
  instead of firing in lockstep — this amortizes the lookups without synchronized bursts.
- **Hunting** — when a predator reaches its quarry (distance² ≤ 1) it rolls a Bernoulli trial
  against `PREDATOR_HUNTING_SUCCESS` (0.3). Success transfers `feedingRate` × prey energy to the
  predator and kills the prey; failure leaves both alive to continue the chase.
- **Feeding (prey)** — reaching a plant transfers `feedingRate` × plant energy to the prey and
  drains the plant to zero.
- **Reproduction** — once per tick a mature organism (`age >= adultAge` genome trait) above its
  reproduction threshold rolls `reproductionRate × deltaTime` as a probability. Reproduction is
  deferred: candidates are collected in scratch vectors during the population loop and actually
  reproduced afterward, so kills earlier in the same frame can't be resurrected. Before the
  parent pays, the offspring's spawn position is checked against the terrain — births into
  water or rock are skipped without charging energy. The parent then pays `*_CHILD_ENERGY`
  and the offspring gets a mutated copy of the parent's `Genome` (`Genome::mutate`), spawning
  within `*_SPAWN_RADIUS` of the parent. A parent that cannot afford the child-energy cost
  does not reproduce (prevents posthumous births that would create energy).
- **Plant budding** — each tick advances a `plantReproPhase` counter
  (`0..PLANT_REPRO_INTERVAL_TICKS-1`); only plants whose phase slot matches the current tick
  are eligible, and each eligible plant must also be mature (`age >= PLANT_ADULT_AGE`) and
  above its reproduction threshold. The budding probability is
  `reproductionRate × deltaTime × terrain.GetEnergyBonus(cell under the plant)`, so plants on
  fertile ground bud more often and plants on poor terrain less. The bud's position is
  terrain-checked before the parent is charged its reproduction threshold.
- **Immigration** — after budding, `spontaneousSpawning` rolls once per species per tick:
  with probability `SPAWN_*_RATE × deltaTime` a new organism of that species appears at a
  uniform random *passable* position (water/rock cells are re-rolled) with its species'
  initial energy and traits, provided the population is below its carrying capacity.
- **World** — positions wrap modulo world width/height (`handleBoundaries`), making the map a
  torus with no edges; the terrain grid wraps identically, so there are no terrain seams.

## Configuration parameters

All parameters are in `EcosystemConfig.h`. Rates marked *per second* are probabilities
multiplied by `deltaTime`; distances are pixels, energies are abstract units.

| Parameter | Default | Description |
|---|---|---|
| `PREY_COUNT` / `PREDATOR_COUNT` / `PLANT_COUNT` | 200 / 50 / 300 | Initial population sizes |
| `PREY_INIT_ENERGY` / `PREY_MAX_ENERGY` | 50 / 150 | Starting and cap energy |
| `PREY_SPEED` | 2.3 px/tick-unit | Desired top speed |
| `PREY_ACCELERATION` | 6.0 px/s² | Rate velocity approaches desired (genome trait, jittered) |
| `PREY_THREAT_RANGE` | 120 px | Predator sensing range that triggers flight (genome trait) |
| `PREY_METABOLISM` | 0.7 /s | Energy burn rate |
| `PREY_REPRO_RATE` / `PREY_REPRO_THRESHOLD` | 0.4 /s / 70 | Reproduction probability rate and required energy |
| `PREY_FEEDING_RATE` | 1.0 | Fraction of plant energy gained per bite |
| `PREY_DETECTION_RANGE` | 70 px | Plant and predator sensing range |
| `PREY_CHILD_ENERGY` / `PREY_SPAWN_RADIUS` / `PREY_MAX_COUNT` | 15 / 20 px / 1500 | Offspring energy, spawn spread, carrying capacity |
| `PREDATOR_INIT_ENERGY` / `PREDATOR_MAX_ENERGY` | 140 / 300 | Starting and cap energy |
| `PREDATOR_SPEED` | 4.5 | Desired top speed (faster than prey) |
| `PREDATOR_ACCELERATION` | 11.0 px/s² | Rate velocity approaches desired (genome trait) |
| `PREDATOR_METABOLISM` | 0.6 /s | Lower burn rate than prey |
| `PREDATOR_REPRO_RATE` / `PREDATOR_REPRO_THRESHOLD` | 0.08 /s / 120 | Reproduction probability rate and required energy |
| `PREDATOR_DETECTION_RANGE` | 50 px | Prey sensing range |
| `PREDATOR_HUNTING_SUCCESS` | 0.3 | Probability a catch succeeds |
| `PREDATOR_FEEDING_RATE` | 1.0 | Fraction of prey energy gained per kill |
| `PREDATOR_CHILD_ENERGY` / `PREDATOR_SPAWN_RADIUS` / `PREDATOR_MAX_COUNT` | 40 / 20 px / 300 | Offspring energy, spawn spread, carrying capacity |
| `SPAWN_PLANT_RATE` / `SPAWN_PREY_RATE` / `SPAWN_PREDATOR_RATE` | 0.05 / 0.05 / 0.02 /s | Spontaneous immigration rates per species |
| `PLANT_INIT_ENERGY` / `PLANT_MAX_ENERGY` | 80 / 120 | Starting and cap stored energy |
| `PLANT_REGEN_RATE` | 10.0 /s | Energy regeneration |
| `PLANT_REPRO_RATE` / `PLANT_REPRO_THRESHOLD` | 0.35 /s / 30 | Budding rate and required energy |
| `PLANT_CHILD_ENERGY` / `PLANT_SPAWN_RADIUS` / `PLANT_MAX_COUNT` | 15 / 25 px / 2000 | Offspring energy, spread, carrying capacity |
| `PLANT_ADULT_AGE` | 20 s | Minimum age before a plant can bud |
| `PLANT_REPRO_INTERVAL_TICKS` | 6 | Phase slots (0–5) that stagger plant budding across ticks |
| `GRID_CELL_SIZE` | 100 px | Spatial grid cell edge length |
| `SENSE_INTERVAL_TICKS` / `SENSE_INTERVAL_MAX_TICKS` | 4 / 8 | Per-organism sense re-query interval is drawn uniformly from this range |
| `TERRAIN_CELL_SIZE` | 40 px | Terrain grid cell edge length (800×800 world ⇒ 20×20 cells) |
| `TERRAIN_WATER_FRACTION` / `TERRAIN_FERTILE_FRACTION` / `TERRAIN_NORMAL_FRACTION` / `TERRAIN_IMPASSABLE_FRACTION` | 0.2 / 0.3 / 0.4 / 0.1 | Target cell-type shares, assigned by one seeded roll per cell |
| `TERRAIN_*_ENERGY_BONUS` | 1.5 / 1.0 / 0.5 / 0.0 | Multiplier on a plant's budding probability by the terrain under it (fertile / normal / water / impassable) |
| `MAX_AGE` | 5000 s | Upper bound on the `maxAge` genome trait |
| `ORGANISM_ADULT_AGE` | 20 s | Initial/jitter center for the heritable `adultAge` reproduction gate |
| `SIMULATION_SEED` | 10 | RNG seed — restart replays the same run |
| `DATA_LOG_FILE` | `simulation_data.csv` | Output CSV written next to the exe |
| `GENOME_MUTATION_RATE` | 0.25 | Per-trait mutation probability at reproduction |
| `GENOME_MUTATION_SIGMA` | 0.1 | Gaussian mutation width (× trait magnitude) |
| `GENOME_SPAWN_JITTER` | 0.5 | Color jitter for initial/migrant genomes |
| `GENOME_MIN/MAX_*` | see `EcosystemConfig.h` | Clamp bounds for speed, acceleration, maxEnergy, metabolism, detectionRange, threatRange, feedingRate, size, huntingSuccessRate, reproductionRate |
| `PREY_STAMINA` / `PREDATOR_STAMINA` | see `EcosystemConfig.h` | `StaminaParams` per species: `max`, `drainWandering`/`drainSearching`/`drainFleeing` (per second by effort tier), `regen` (per second while resting), `resumeFraction` |

Keyboard controls: **Space** pause, **Up/Down** time scale ±0.5, **R** restart with the
same seed, **N** restart with a new random seed, **Esc** quit. `--seed`/`--seed random`
and `--csv` also apply to the interactive window.

## Headless & CLI mode

The same executable runs without a window for scripted experiments and
verification:

```
Ecosystem.exe --headless --ticks 36000 --seed 10 --csv out.csv
Ecosystem.exe --selftest
Ecosystem.exe --headless --bench --ticks 60000 --seed 10
```

| Flag | Effect |
|---|---|
| `--headless` | Run `--ticks` fixed steps (60 Hz) with no SFML window, then exit. |
| `--selftest` | Run built-in correctness checks (spatial-grid vs brute force, run-to-run determinism, stat sanity) and exit. |
| `--bench` | With `--headless`, also report wall-clock time per tick. The `ScopedTimer` phase breakdown still prints to stdout about once per wall-clock second. |
| `--ticks N` | Fixed steps to run (default 36000 ≈ 600 sim-seconds). |
| `--seed S` | RNG seed, or `random` for a seed drawn from `std::random_device` (default `SIMULATION_SEED`). Same seed + same flags ⇒ bit-identical CSV. |
| `--csv PATH` | Output CSV path (default: `simulation_data.csv` next to the exe). One row per simulated second: population counts, average energies, per-trait genome means (including `adult_age`), and per-trait genome standard deviations (`*_sd` columns). |

`Simulation::stepFixed()` performs exactly one 60 Hz simulation step; the GUI
path (`update()`) is a real-time accumulator that calls it, so headless runs
exercise identical logic.

## Development & experimental pipeline

The project is developed as a measure–change–verify loop. Every change is
gated on the same pipeline before it is considered done:

1. **Correctness gate** — `Ecosystem.exe --selftest` must print
   `SELFTEST PASSED`. The suite covers the spatial grid against a brute-force
   toroidal reference, terrain generation and wrap-around behavior, genome
   inheritance/mutation bounds, the `adultAge` gate, two-run determinism
   (aggregate stats *and* organism positions bit-identical), and
   population/energy accounting invariants.
2. **Determinism check** — two `--headless` runs with the same `--seed` must
   produce byte-identical CSVs (`fc /b` or `git diff --no-index`). Any
   nondeterminism is a bug: the shared `std::mt19937` stream is the only
   source of randomness.
3. **Performance gate** — `--headless --bench --ticks 60000` reports wall-clock
   time per tick, and `ScopedTimer` prints the per-phase breakdown to stdout.
   Release|x64 is the reference configuration (~0.05 ms/tick at moderate
   population); Debug runs are diagnostic only.
4. **Experiment sweep** — multi-seed studies are scripted by invoking
   `--headless --ticks N --seed S --csv out_S.csv` once per seed
   (`--seed random` draws seeds from `std::random_device`). Typical study
   shape: fixed tick horizon (e.g. 72000 ticks ≈ 1200 sim-seconds), dozens of
   seeds, one CSV per run.
5. **Analysis** — the per-second CSVs (population counts, average energies,
   per-trait genome means and `*_sd` standard deviations) are plotted
   externally into the SVG figures shown under *Observations* and diffed
   against a baseline CSV to quantify behavioral changes.
6. **A/B binaries** — `Ecosystem_before.exe` and `Ecosystem_after.exe` in the
   repo root are kept snapshots of the pre- and post-change executables so an
   experiment can compare old vs. new mechanics on identical seeds without
   rebuilding either side.

Representative experiment: the stabilization work went through ~7 iterative
tuning rounds (~20 parameters), then mechanics were added incrementally
(immigration + mutation → genome genetics → terrain + `adultAge` gating).
Each step was validated by a 60-seed × 1200 sim-second sweep; older builds
are reproduced either from the `Ecosystem_before.exe`/`Ecosystem_after.exe`
snapshots or, for commits predating `--headless`, from a `git worktree` with
a small seedable-constructor patch and a minimal step-loop harness — see
*Results summary* for the measured outcome.

## Performance considerations

The dominant cost in a naive implementation would be the O(n²) "find nearest" search every
organism performs every tick. This simulation avoids that with:

- **Spatial grids** — `SpatialGrid` buckets each population into 100 px cells. `nearest()` only
  scans cells overlapping the query radius, reducing each sense query from O(n) to roughly
  O(local density). The world is 800×800, so there are only 8×8 cells per grid.
- **Cached sensing** — each organism stores its last target and only re-queries the grid on its
  own randomized interval (4–8 ticks, with staggered initial phases) or when the cached target
  dies, cutting grid queries by ~6× on average without synchronized bursts. Resting organisms
  skip sensing entirely — stamina exhaustion is also a (small) computational saving.
- **Grid rebuild timing** — `plantGrid` and `predatorGrid` are rebuilt once before the prey loop;
  `preyGrid` is rebuilt once after prey have moved, so predators always sense post-move prey
  positions. Newborns appear in the grids one frame later, which is an accepted approximation.
- **Allocation reuse** — reproduction candidate lists and the renderer's position buffers are
  cleared, not reallocated, each frame; population vectors are `reserve`d at startup.
- **Deferred destruction** — dead organisms move into a one-frame "graveyard" before deletion so
  cached target pointers held by other organisms remain valid until the next validation pass.
- **Instrumentation** — `ScopedTimer` wraps each `update()` phase and prints a per-second report
  (`update.total`, `update.rebuildGrids`, `update.preyLoop`, `update.predatorLoop`,
  `update.reproduce`, `update.cleanup`, `plantSpawning`, `spontaneousSpawning`,
  `calculateAvgs`) to stdout, making hot spots directly observable at runtime.
  Per-organism timers (`sense*`, `handle*`, `reproduce`) are compiled out unless
  `ECOSYSTEM_PROFILE` is defined, since they cost several clock reads per entity
  per tick.

Measured headless throughput (Release|x64, seed 10, 800×800 world, 60 Hz fixed step,
`--headless --bench`, current build with inertial movement + stamina):

- **60000 ticks / 1000 sim-s**: 17.6 s wall ⇒ ~0.29 ms/tick, finishing at
  prey 376 / predators 111 / plants 2000. Throughput is strongly
  population-dependent: the same run shape at prey cap (1500) measured
  ~0.55 ms/tick, roughly 3× slower — `update.preyLoop` sensing dominates.
- Debug|x64 is roughly 15–30× slower — use Release for long runs.

## Observations

Measured from headless runs of the shipped configuration (`SIMULATION_SEED = 10`,
800×800 world, 60 Hz fixed timestep, logged once per simulated second):

- **Extinction is rescuable, not absorbing.** In a 60-seed × 1200 sim-second
  sweep (seeds 1–60), prey hit zero at some point in ~65% of HEAD runs — yet
  **53% of all seeds recovered** to a living prey population by the end,
  thanks to spontaneous immigration. A rebuilt pre-immigration baseline
  (`4a00981`, see *Development & experimental pipeline*) shows **0% recovery**:
  once a species hits zero it stays zero. The same sweep finishes with all
  three trophic levels alive in **52/60 (87%)** of HEAD runs vs 47/60 (78%)
  for the pre-terrain binary.
- **Populations saturate the raised caps.** With `PREY_MAX_COUNT = 1500`,
  `PREDATOR_MAX_COUNT = 300`, and `PLANT_MAX_COUNT = 2000`, a 600 sim-second seed-10 run
  finishes with prey ≈ 1500, predators ≈ 297, and plants ≈ 2000 — all three trophic levels
  pressing against their carrying capacities (births ≈ 21.6k, deaths ≈ 20.0k). Predation
  no longer holds prey far below cap at these densities; energy, not numbers, is the
  limiting factor.
- **Genome traits drift under selection.** Mean traits move steadily over ~600 s —
  e.g. prey speed 2.30 → 6.81, prey detection range 70.0 → 27.4, prey reproduction
  rate 0.39 → 0.81, predator speed 4.54 → 6.79, predator reproduction rate
  0.08 → 0.24, mean generation 0 → 46 (prey) / 5 (predators). Faster, more fecund
  phenotypes are being selected for in both species.
- **Standing genetic variation persists.** Per-trait standard deviations stay clearly
  non-zero all run (e.g. prey speed σ ≈ 0.5–0.8, prey detection σ ≈ 8–12, prey max-age
  σ ≈ 300–500), so the population does not converge to a single clone — mutation
  (`GENOME_MUTATION_RATE = 0.25`) continuously replenishes variance that selection
  and drift erode.
- **Trait bounds hold.** Every logged trait mean stays inside its `GENOME_MIN/MAX`
  clamp, and `--selftest` verifies mutated offspring never leave the bounds.
- **Vegetation acts as a stable base.** Plants quickly reach their carrying capacity and
  stay there; their large energy budget (max 120, regen 10/s) buffers the herbivore
  level against grazing pressure.
- **Determinism.** Because the seed is fixed, every run replays this same trajectory —
  useful for comparing parameter changes against `simulation_data.csv`.

Population counts logged over a ~600 s headless run (`mutation_run.csv`, seed 10):

![Population dynamics over time](population_graph.svg)

Average energy is the *leading* indicator behind those count curves — reproduction only
happens above an energy threshold, so energy dips predict the population crashes that
follow a few dozen seconds later:

![Average organism energy over time](energy_graph.svg)

- **Prey energy** (blue) tracks food intake vs. the 0.7/s metabolism burn. It spends most
  of the run below the prey reproduction threshold (70, dashed), which is why prey births
  come in pulses rather than continuously — and why a run of low-energy prey precedes a
  population crash.
- **Predator energy** (red) rarely approaches its much higher reproduction threshold (120,
  dashed) and its max energy cap (300): failed hunts (70% of catches) and the 0.6/s
  metabolism keep most predators too poor to breed, which is what holds predator numbers
  down even with the raised cap.

### Genome trait evolution

Per-trait means and standard deviations are logged every simulated second
(`*_sd` columns in the CSV). Over ~600 s both species show directional drift with
persistent variance:

![Genome trait means over time](genome_trait_means.svg)

![Genome trait standard deviations over time](genome_trait_stddev.svg)

Notable trajectories (prey / predator mean at t≈1 s → t≈600 s):

| Trait | Prey | Predator | Interpretation |
|---|---|---|---|
| speed | 2.30 → 6.81 | 4.54 → 6.79 | Faster phenotypes favored in both species |
| metabolism | 0.70 → 0.44 | 0.60 → 0.48 | Lower burn rate selected once speed pays off |
| detection | 70.0 → 27.4 | 49.7 → 46.5 | Shorter ranges suffice at high population density |
| repro rate | 0.39 → 0.81 | 0.08 → 0.24 | Fecundity under strong selection in both species |
| size | 3.01 → 2.04 | 5.00 → 4.69 | Slight shrinkage; no strong size selection |
| hunt rate | — | 0.31 → 0.25 | Hunting success drifts down slightly |
| generation | 0 → 46 | 0 → 5 | ~46 prey / ~5 predator generations elapsed |

Fraction of seeds with all three trophic levels alive over the 1200 sim-second
sweep (`coexistence.svg`, 60 seeds each):

![Coexistence survival across seeds](coexistence.svg)

### Results summary

Measured on a 60-seed × 1200 sim-second sweep (seeds 1–60,
`--headless --ticks 72000`). Three builds were compared: the
pre-stabilization baseline rebuilt from commit `4a00981` (400×400 world,
pre-immigration/mutation parameters — a *different* ecosystem configuration,
shown for historical context), the `Ecosystem_before.exe` snapshot
(post-genetics, pre-terrain), and `Ecosystem_after.exe` / HEAD.

| Metric | `4a00981` baseline* | pre-terrain binary | HEAD |
|---|---|---|---|
| Final all-three-alive | 56/60 (93%) | 47/60 (78%) | **52/60 (87%)** |
| Any species ever hits zero | 7% | 78% | 68% |
| Zero-then-recovered (prey) | 0% — extinction is permanent | 43% | **53%** |
| Final predators ≥ 5 | ~90% | 93% | **100%** |
| Predator floor (10th-pct of run-minimum) | 2 | 4 | **7** |
| Mean final population (all-alive seeds) | prey 733 / pred 214 / plant 765 | prey 716 / pred 157 / plant 1542 | prey 194 / pred 60 / plant 1878 |
| Genome trait drift over 600 sim-s | None (clonal populations) | Directional selection on speed, metabolism, detection, fecundity; σ stays > 0 | Same |
| Throughput (`--bench`, 60k ticks) | ~25 s wall per 1200 sim-s run (Release harness) | — | ~0.052 ms/tick, `update.total` ≈ 37–58 µs/call |

\* The baseline rebuild needed a small local patch (seedable `Ecosystem`
constructor + a `headless_main.cpp` harness) because `--headless`/`--seed`
did not exist yet and the RNG was `std::random_device`-seeded; the harness
and worktree live outside the repo (`../Ecosystem-baseline`). Its higher
raw survival reflects the smaller 400×400 world and different parameter set —
the meaningful comparison is the last two columns, which differ only by the
terrain/`adultAge`/staggered-reproduction change.

### Reevaluation — inertia, stamina & threat sensing

The movement model changed substantially since the sweep above: organisms now have
momentum (`velocity` integrates toward `direction × speed` at the genome's
`acceleration` trait instead of teleporting each tick), prey sense predators out to a
dedicated `threatRange` trait (120 px vs 70 px food range), and both species carry a
stamina budget that forces rest cycles after sustained burst effort. A fresh
24-seed × 1200 sim-second sweep (seeds 1–24, `--headless --ticks 72000`) against the
previous HEAD configuration:

| Metric | Previous HEAD (60 seeds) | Current build (24 seeds) |
|---|---|---|
| Final all-three-alive | 52/60 (87%) | **24/24 (100%)** — but several finish near-extinct (prey = 2 on two seeds, predators = 3 on one) |
| Any species ever hits zero | 68% | **29%** (7/24: six prey crashes, one total plant wipeout on seed 1) |
| Zero-then-recovered (prey) | 53% | 25% — every zero recovered via immigration |
| Final predators ≥ 5 | 100% | 23/24 (96%) — outcomes are bimodal: 7/24 hit the 300 cap, the rest crash to 3–89 |
| Mean final population | prey 194 / pred 60 / plant 1878 | prey ~672 / pred ~104 / plant ~1854 |
| Stamina rest cycles | n/a | Rare at shipped values (`PREY_STAMINA.max = 500`, `PREDATOR_STAMINA.max = 1000` — ~28 s / ~40 s of continuous burst before exhaustion); the mechanic is a safety valve, not a dominant constraint |

What changed ecologically:

- **Fewer outright crashes, more near-misses.** The zero-count rate dropped
  68% → 29%, but endings are more polarized: populations either sit at a cap
  or linger at single digits. Inertia makes pursuit less lethal (predators
  can't pivot onto fleeing prey) while `threatRange` > `detectionRange` makes
  prey bolt earlier — together they soften top-down control enough that prey
  frequently recover to cap, but predators starve in the crashes.
- **Predator dynamics are boom–bust.** Seven of 24 seeds finish with
  predators pinned at `PREDATOR_MAX_COUNT = 300`; the rest end in single
  digits. Successful predator lineages explode; failed ones persist only via
  immigration.
- **Vegetation is not immune.** Seed 1's plant population hit absolute zero
  mid-run and recovered to only 36 by t = 1200 s — the slowest rescue of any
  species (`SPAWN_PLANT_RATE = 0.05`/s). Worth watching if plant crashes
  become common.
- **Selection now acts on movement traits.** Over 1200 sim-s (seed 3):
  prey `acceleration` 6.0 → 8.0 and `threatRange` 120 → 83 — prey evolve
  *shorter* threat sense, consistent with fleeing less (and thus spending
  less stamina/energy). Predator `acceleration` 10.7 → 12.3, speed 4.6 → 5.4.
  Both new traits mutate, inherit, and stay inside their `GENOME_MIN/MAX`
  bounds (`--selftest` covers this).

### Conclusions

- **Immigration converted extinction from absorbing to rescuable.** Populations
  still crash — prey hits zero in ~2/3 of runs — but random migrants now
  restart them (0% → 53% recovery). This, not a perfectly balanced ecology, is
  what produces the high all-alive rate.
- **Terrain + `adultAge` gating improved robustness.** Between the two
  shipped binaries, final all-alive rose 78% → 87%, the predator floor rose
  (run-minimum p10: 4 → 7; final predators ≥ 5: 93% → 100%), and mean final
  prey dropped 716 → 194 — stronger top-down control at the same caps.
- **Energy is the real currency.** Population counts look "healthy" at cap,
  but average energy hovers near or below reproduction thresholds, so births
  arrive in pulses and predator fecundity stays low (hunt success ≈ 0.3,
  70% of catches fail). Abundance masks energetic precarity.
- **Selection is fast and directional.** With `GENOME_MUTATION_RATE = 0.25`
  and ~46 prey generations per 600 sim-s, measurable trait drift appears
  within minutes of sim time — speed and fecundity rise, metabolism and
  detection range fall. Standing variance persists because mutation
  continuously replenishes it.
- **Determinism makes iteration cheap.** Bit-identical replay per seed means
  every behavioral claim in this README is reproducible with a single CLI
  invocation, and regressions are caught by diffing CSVs rather than
  eyeballing the windowed sim.

## Limitations

- **Terrain is static and random** — the map is generated once from the seed with no spatial
  coherence (no continents, rivers, or elevation); cell types are independent rolls, so
  "fertile" areas are scattered noise rather than regions. Terrain affects movement,
  reproduction placement, and plant budding rate only — it does not change metabolism,
  detection, or predation.
- **Instant, omniscient-ish sensing** — detection is a hard radius check with no occlusion,
  line-of-sight, or sensor noise; prey use a separate `threatRange` trait for predators but
  both ranges are still perfect circles.
- **Evasion is purely reactive** — prey flee directly away from the nearest predator's
  position (no lead prediction, herding, or cover-seeking); terrain only blocks movement
  and is not used for stealth.
- **No physical interaction** — organisms pass through each other; "catching" is purely a
  distance² ≤ 1 check, and there is no collision or body size.
- **Single-parent reproduction** — `Genome::inherit` (two-parent crossover) exists and is
  unit-tested, but live reproduction uses single-parent `Genome::mutate`; there is no
  mate choice or sexual recombination in the simulation.
- **Plants never die of old age** — vegetation is removed only when fully consumed; there is no
  senescence or spatial turnover of plant locations.
- **Simplified energy flow** — a predator gains energy only from live prey kills (failed hunts
  yield nothing), and prey gain energy only from standing plants; there is no scavenging.
  Energy is also not strictly conserved: `gainEnergy` clamps at `maxEnergy` (excess is
  destroyed), and a killed prey's unharvested energy vanishes rather than transferring to
  the predator.
- **Single-threaded** — the update loop is sequential; no parallelism across populations.
- **Population caps are hard walls** — reproduction silently fails once `*_MAX_COUNT` is
  reached, so carrying capacities act as abrupt truncation rather than density-dependent rates.
- **Artificial rescue mechanisms** — spontaneous immigration is a stabilization crutch, not
  biology: real ecosystems have no uniform "seed rain". It masks (rather than fixes) the
  model's tendency toward absorbing extinctions.

## Build instructions

- **IDE**: Visual Studio (the repo contains `Ecosystem.slnx` / `Ecosystem.vcxproj`).
- **C++ standard**: C++20 (`stdcpp20` is set for all configurations in the project file).
- **Dependencies**: SFML **3.x** (the project ships against the `sfml-*-3.dll` binaries in the
  repo root). Required modules: `sfml-graphics`, `sfml-window`, `sfml-system`, `sfml-audio`.
  Set the SFML include directory (`<SFML/Graphics.hpp>` etc.) and library directory in the
  project's VC++ Directories, or add the SFML build via CMake/vcpkg if preferred.
- **Platform**: Windows x64 (Debug and Release configurations are already defined; the `-d`
  suffixed DLLs are the debug builds).
- **Run**: build the `Ecosystem` project and run the produced executable. The simulation writes
  `simulation_data.csv` next to the exe on exit.
