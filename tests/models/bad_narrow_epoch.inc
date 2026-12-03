// Invalid: EPOCH on a 16-bit word has < 30 payload bits (practical wrap-around ABA).
BEGIN_ATOMIC_MACHINE(BadNarrowEpoch, std::uint16_t)
  STATE(Idle)
  STATE(Locked)
  EPOCH(epoch)
  INIT(Idle)
  EXCLUSIVE(Locked)

  OP_CAS(Lock, Idle, Locked, KEEP)
  OP_TOKEN(Unlock, Locked, Idle, INC)
END_ATOMIC_MACHINE
