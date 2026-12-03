// Reference-counted lease with resurrection-proof TryRetain and atomic
// last-release transition Alive(1) -> Dead(0).
BEGIN_ATOMIC_MACHINE(RefLease, std::size_t)
  STATE(Alive)
  STATE(Dead)

  COUNTER(refs)
  INIT(Alive)
  INIT_PAYLOAD(1)
  TERMINAL(Dead)

  OP_CAS_WHEN_NONZERO(TryRetain, Alive, Alive, INC)
  OP_DEC_TO(Release,             Alive, Dead)
END_ATOMIC_MACHINE
