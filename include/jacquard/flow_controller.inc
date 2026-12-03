// Single-word atomic protocol matching flux_foundry::flow_controller:
// low 2 bits encode mode (None=0, Hard=1, Soft=2, Locked=3), upper bits hold
// monotonic epoch preventing reentrant submit/unlock ABA.
BEGIN_ATOMIC_MACHINE(FlowController, std::size_t)
  STATE(None)
  STATE(Hard)
  STATE(Soft)
  STATE(Locked)

  EPOCH(epoch)
  INIT(None)
  TERMINAL(Hard)
  TERMINAL(Soft)
  EXCLUSIVE(Locked)

  OP_CAS(Lock,            None,   Locked, KEEP)
  OP_TOKEN(ClaimLock,     Locked, Locked, INC)
  OP_TOKEN(Unlock,        Locked, None,   INC)
  OP_CAS_WAIT(CancelSoft, None,   Soft,   KEEP, Locked)
  OP_CAS_WAIT(CancelHard, None,   Hard,   KEEP, Locked)
END_ATOMIC_MACHINE
