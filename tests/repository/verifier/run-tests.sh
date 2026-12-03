#!/bin/sh
# Run from the repository root with TMPDIR set to the invocation build scratch.
set -eu
: "${TMPDIR:?set TMPDIR to the invocation build scratch directory}"
: "${TLA2TOOLS_JAR:?set TLA2TOOLS_JAR to the supplied TLC archive}"
root=$PWD
work=$(mktemp -d "$TMPDIR/jacquard-verifier.XXXXXXXX")

run_case() (
    set -eu
    module=$1
    cd "$work/$module"
    c++ -std=c++14 -Wall -Wextra -Werror -pedantic-errors \
        -I"$root/include" -I. consumer.cpp -o consumer
    ./consumer
    c++ -std=c++14 -Wall -Wextra -Werror -pedantic-errors \
        -I"$root/include" -I. '-DSM_DEF="machine.inc"' \
        "$root/tools/emit_atomic_tla.cpp" -o emit
    test "$(./emit name)" = "$module"
    ./emit > "$module.tla"
    ./emit cfg > "$module.cfg"
    if [ "$module" = VerifierInitWrap ]; then
        printf '\nINVARIANT AcquisitionStamp\n' >> "$module.cfg"
        sed -i '/^====/i AcquisitionStamp == state.mode = "Held" => state.payload = 3' "$module.tla"
    fi
    java -XX:+UseParallelGC "-Djava.io.tmpdir=$work" -cp "$TLA2TOOLS_JAR" \
        tlc2.TLC -workers 1 "$module.tla" > tlc.log 2>&1
)

mkdir -p "$work/VerifierInitWrap" "$work/VerifierEventNames"
cat > "$work/VerifierInitWrap/machine.inc" <<'EOF'
BEGIN_ATOMIC_MACHINE(VerifierInitWrap, unsigned)
  STATE(Open)
  STATE(Held)
  INIT(Open)
  FIELD(stamp, 2, Wrapping)
  INIT_PAYLOAD(2)
  OP_FIELDS(Advance, Open, Held, FIELD_RULE(stamp, Any, Inc))
END_ATOMIC_MACHINE
EOF
cat > "$work/VerifierInitWrap/consumer.cpp" <<'EOF'
#define SM_DEF "machine.inc"
#include "jacquard/atomic_machine.hpp"
int main() {
  jacquard::VerifierInitWrap::Machine m;
  if (m.payload() != 2u) return 1;
  const auto result = m.Advance();
  return !result.committed || result.payload != 3u || m.payload() != 3u;
}
EOF

cat > "$work/VerifierEventNames/machine.inc" <<'EOF'
BEGIN_ATOMIC_MACHINE(VerifierEventNames, unsigned)
  STATE(Open)
  STATE(Held)
  INIT(Open)
  FIELD(stamp, 1, Wrapping)
  OP_FIELDS(Acquire, Open, Held, FIELD_RULE(stamp, Any, Inc))
  OP_FIELDS_TOKEN(Acquire_Enabled, Held, Open, FIELD_RULE(stamp, Any, Keep))
END_ATOMIC_MACHINE
EOF
cat > "$work/VerifierEventNames/consumer.cpp" <<'EOF'
#define SM_DEF "machine.inc"
#include "jacquard/atomic_machine.hpp"
int main() {
  jacquard::VerifierEventNames::Machine m;
  const auto acquired = m.Acquire();
  if (!acquired.committed) return 1;
  return !m.Acquire_Enabled(acquired.token).committed ||
         m.state() != jacquard::VerifierEventNames::State::Open;
}
EOF

result=0
for module in VerifierInitWrap VerifierEventNames; do
    printf '\n=== %s ===\n' "$module"
    set +e
    run_case "$module"
    rc=$?
    set -e
    if [ -f "$work/$module/tlc.log" ]; then cat "$work/$module/tlc.log"; fi
    if [ "$rc" -ne 0 ]; then
        printf '%s failed with status %s; artifacts: %s\n' "$module" "$rc" "$work/$module" >&2
        result=1
    fi
done
exit "$result"
