#define SM_DEF "models/bad_packed_fields.inc"
#include "jacquard/atomic_machine.hpp"

int main() {
  jacquard::BadPackedFields::Machine machine;
  return machine.Advance().committed ? 0 : 1;
}
