// Minimal mode-only single-winner atomic latch (no payload field).
BEGIN_ATOMIC_MACHINE(OneShot, std::uint32_t)
  STATE(Armed)
  STATE(Fired)

  INIT(Armed)
  TERMINAL(Fired)

  OP_CAS(Fire, Armed, Fired, KEEP)
END_ATOMIC_MACHINE
