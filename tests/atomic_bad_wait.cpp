#define SM_DEF "models/bad_atomic_wait.inc"
#include "jacquard/atomic_machine.hpp"

int main() {
  jacquard::BadAtomicWait::Machine m;
  return m.TryOp().committed ? 0 : 1;
}
