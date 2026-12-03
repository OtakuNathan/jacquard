// Invalid: OP_CAS_WAIT spins on a TERMINAL state (Guaranteed livelock).
BEGIN_ATOMIC_MACHINE(BadAtomicWait, std::size_t)
  STATE(Open)
  STATE(Closed)
  INIT(Open)
  TERMINAL(Closed)

  OP_CAS_WAIT(TryOp, Open, Closed, KEEP, Closed)
END_ATOMIC_MACHINE
