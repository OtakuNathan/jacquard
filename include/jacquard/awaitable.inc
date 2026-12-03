// Multi-state awaitable completion latch: Cancel atomically transitions from
// either Idle or Armed into Canceled, racing safely against Arm and Resume.
BEGIN_ATOMIC_MACHINE(Awaitable, std::uint32_t)
  STATE(Idle)
  STATE(Armed)
  STATE(Resumed)
  STATE(Canceled)

  INIT(Idle)
  TERMINAL(Resumed)
  TERMINAL(Canceled)

  OP_CAS(Arm,             Idle,  Armed,    KEEP)
  OP_CAS(Resume,          Armed, Resumed,  KEEP)
  OP_CAS_FROM_ANY(Cancel,        Canceled, KEEP)
END_ATOMIC_MACHINE
