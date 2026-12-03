// Single-word admission gate matching flux_foundry::detail::close_gate:
// low 1 bit encodes Open/Closing, upper bits hold outstanding ticket count.
BEGIN_ATOMIC_MACHINE(CloseGate, std::size_t)
  STATE(Open)
  STATE(Closing)

  COUNTER(pending)
  INIT(Open)
  TERMINAL(Closing)

  OP_CAS(TryAcquire,      Open, Open,    INC)
  OP_CAS(Close,           Open, Closing, KEEP)
  OP_CAS(CloseWithTicket, Open, Closing, INC)
  OP_ANY(Release,                        DEC)
END_ATOMIC_MACHINE
