# Packed fields and named atomic events

Use `FIELD(name, bits, Checked)` for a bounded unsigned counter and
`FIELD(name, bits, Wrapping)` for a modular stamp. A packed machine replaces
`COUNTER`/`EPOCH` and their operation forms with field declarations and named
field events. Fields occupy consecutive bits above the low mode bits, in
order of declaration. Field widths must be positive; all fields and mode bits
must fit in `WordType` at compile time. `payload()`, `Result::payload`,
`INIT_PAYLOAD`, and the optional initial-payload constructor refer to the first
field. The other fields start at zero.

For example, put this in `stamped_count.inc` and include
`jacquard/atomic_machine.hpp` with `SM_DEF` set to that file:

```cpp
BEGIN_ATOMIC_MACHINE(StampedCount, std::uint32_t)
  STATE(Open)
  STATE(Held)
  INIT(Open)
  EXCLUSIVE(Held)
  FIELD(count, 8, Checked)
  FIELD(generation, 23, Wrapping)

  OP_FIELDS(Add, Open, Open, FIELD_RULE(count, Any, Inc))
  OP_FIELDS(Take, Open, Held,
            FIELD_RULE(count, NonZero, Dec),
            FIELD_RULE(generation, Any, Inc))
  OP_FIELDS_TOKEN(Release, Held, Open, FIELD_RULE(count, Any, Keep))
END_ATOMIC_MACHINE
```

Each `FIELD_RULE(field, guard, update)` takes `Any`, `Zero`, or `NonZero`
and `Keep`, `Inc`, or `Dec`. Name a field at most once per event; omitted
fields are preserved. A checked update rejects overflow or underflow; a
wrapping update is modulo `2^bits`. The source mode and all field rules use
one snapshot. `Take` rejects a zero count; otherwise the decrement, stamp
increment, and mode transition commit in one CAS. There is no public
compare-and-swap, desired-word setter, or arbitrary C++ guard callback.

`OP_FIELDS` rejects an ineligible snapshot without writing. After a failed
weak CAS it retries against the newly observed word, rechecking every rule.
`OP_FIELDS_WAIT(Name, From, To, WaitState, rules...)` also reloads while it
observes the designated wait state. `OP_FIELDS_TOKEN` takes a snapshot token
and attempts one strong exact-word comparison if the token is eligible. It
never retries with a newer token on a comparison failure. `raw()` and
`snapshot()` are read-only; decode multiple fields from the same raw word with
`MachineDefinition::unpack_field(raw, MachineDefinition::Field::name)` to avoid
mixing observations from different loads.

## SpinRWLock writer generations

Use the **successful acquisition's** token for release:

```cpp
jacquard::SpinRWLock::Machine lock;
const auto acquired = lock.TryWriteLock();
if (acquired) {
  // Use the protected data here.
  lock.WriteUnlock(acquired.token);
}
```

`ReadLock` still waits while write-locked; `ReadUnlock` still rejects a zero
count or the wrong mode. `TryWriteLock` requires zero readers and changes the
mode and generation in the same CAS. Reader operations and writer release
preserve the generation. A retained writer token cannot release a later writer
with a different generation; a rejected release does not unlock that writer.
`payload()` and `Result::payload` still report readers, but `raw()` now includes
the generation and is not the old RWLock encoding. The serial engine and the
legacy single-payload atomic declarations, events, and models are unchanged.

The RWLock uses a `size_t` word: on a 64-bit word the split is 1 mode bit,
16 reader bits (65,535 readers), and 47 generation bits; on a 32-bit word it
is 1/8/23 (255 readers). At reader capacity `ReadLock` can reject; check its
result. More reader bits mean a shorter generation cycle. An old token can
match again after `2^generation_bits` subsequent successful writer acquisitions;
the protection requires that no retained token be presented after it could
survive a full cycle. Tokens are copyable, constructible from raw bits, and
not instance-bound authority, leases, or proof of ownership. This change does
not make reader counts into reader ownership checks.

## Verification and limits

The C++14 engine and emitter read the same field widths, policies, guards and
updates. The packed TLA+ model represents the complete word as one record,
compares that record as a unit, and checks ordinary load/compare/reload
interleavings. A successful modeled token release saves a copy of its input;
`JQReplay_WriteUnlock` presents that copy to the **same** token event rules, not
to a state setter. Generated operators are prefixed by role so event names
cannot collide with helpers. `Max_payload` and `Max_field_<name>` are model
bounds; the generated config uses binary masks for wrapping fields, large
enough to represent the initial value. The
RWLock configurations use two readers and a one-bit generation; the stamp
really wraps modulo two, not at a saturating bound. These are verification
parameters, not production field widths.

- On the original C++ engine and `rwlock.inc`, the regression acquired, released,
  reacquired, then presented the first token. It failed at
  `!lock.WriteUnlock(retained).committed` (exit 134): the stale release committed.
  The same sequence now rejects and leaves the second acquisition intact.
- `test_atomic` and `test_atomic_noexcept` exercise that trace, the concurrent
  reader/writer test, and an independent packed declaration with a zero guard,
  checked overflow, a two-field update, rejection before a full generation
  cycle, and exact-word alias after a cycle. Negative compilation covers an
  overfull word and duplicate field rules.
- TLC checked writer exclusion and the model's exclusive-mode bookkeeping
  across the unrestricted small RWLock model (184,256 distinct states). The
  separate before-cycle model checked `NoStaleTokenCommit` (27,584 distinct
  states). Its replay witness reached a rejected release after reacquisition:
  the saved stamp was `1`, the current writer's stamp was `0`, and the writer
  remained locked. The unrestricted wrap witness reached writer stamps
  `1 → 0 → 1`; replay of the first token then committed as expected. The
  broken-writer mutant still violates `WriterExcludesReaders` when the zero
  guard is removed. An independent packed fixture also checks the emitted
  multi-field updates and guards. The existing FlowController witnesses and
  mutants still pass their expected-counterexample checks.

The packed model has two actors and bounded fields; it tracks the latest
successful ordinary-event result and one retained released snapshot per
actor, not arbitrary token copies, issuance or forging. `owner` and
`NoDataRace` describe ghost bookkeeping and modeled exclusive entries, not C++
ownership or a memory-model proof. The legacy emitter still uses its own
bounded payload/epoch and actor/token abstractions. Neither model establishes
instance identity, properties of arbitrary external memory, C++ memory
ordering, or fairness. No GenMC run was performed.

### Reproduction

From the isolated repository, using the supplied TLC 2.19 projection:

```sh
cmake -S . -B build-cas -DTLA2TOOLS_JAR=/pal/references/source_0_tla2tools_jar/source_0_tla2tools.jar.txt
cmake --build build-cas -j 4
ctest --test-dir build-cas --output-on-failure -j 3
```

Result: **68/68 tests passed**, including 30 TLC checks (expected
counterexamples count as passing checks) and both C++14 atomic runtime builds.
The TLC traces are under `build-cas/tla/<test-name>/tlc.log`.

For baseline evidence, before modifying the engine or the lock declaration,
we compiled the new `tests/test_atomic.cpp` with only the packed fixture
include, function, and call omitted:

```sh
mkdir -p build-baseline
sed '/^#define SM_DEF "models\/packed_fixture.inc"/,+1d; /^void test_packed_fixture()/,/^}/d; /  test_packed_fixture();/d' \
  tests/test_atomic.cpp > build-baseline/test_atomic.cpp
c++ -std=c++14 -pedantic-errors -Iinclude -pthread build-baseline/test_atomic.cpp -o build-baseline/test_atomic
(ulimit -c 0; build-baseline/test_atomic)
```

### Patch paths

- Engine and example: `include/jacquard/atomic_core.hpp`,
  `include/jacquard/atomic_machine.hpp`, `include/jacquard/rwlock.inc`.
- Emission: `tools/emit_atomic_tla.cpp`, `tools/emit_atomic_fields_tla.hpp`.
- C++ checks and integration: `tests/test_atomic.cpp`, `tests/atomic_bad_fields.cpp`,
  `tests/models/packed_fixture.inc`, `tests/models/bad_packed_fields.inc`,
  `tests/CMakeLists.txt`.
- TLC: `tests/models/PackedFixtureProperties.tla`,
  `tests/models/PackedFixtureProperties.cfg`, `tests/models/SpinRWLockProperties.cfg`,
  `tests/models/SpinRWLockBeforeCycle.tla`, `tests/models/SpinRWLockBeforeCycle.cfg`,
  `tests/models/SpinRWLockReplayWitness.cfg`, `tests/models/SpinRWLockWrapWitness.cfg`,
  `tests/models/SpinRWLockBrokenWriter.tla`, `tests/models/SpinRWLockBrokenWriter.cfg`.
- Documentation for README integration: `ATOMIC_FIELDS.md`. `README.md` itself
  is untouched.
