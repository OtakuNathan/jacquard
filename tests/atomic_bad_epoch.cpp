#define SM_DEF "models/bad_narrow_epoch.inc"
#include "jacquard/atomic_machine.hpp"

int main() {
  jacquard::BadNarrowEpoch::Machine m;
  return m.Lock().committed ? 0 : 1;
}
