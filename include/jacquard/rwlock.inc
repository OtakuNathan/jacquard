// Single-word reader/writer spin lock: TryWriteLock succeeds only when
// readers == 0; ReadLock waits while WriteLocked.
BEGIN_ATOMIC_MACHINE(SpinRWLock, std::size_t)
  STATE(Unlocked)
  STATE(WriteLocked)

  COUNTER(readers)
  INIT(Unlocked)
  EXCLUSIVE(WriteLocked)

  OP_CAS_WAIT(ReadLock,          Unlocked,    Unlocked,    INC,  WriteLocked)
  OP_CAS(ReadUnlock,             Unlocked,    Unlocked,    DEC)
  OP_CAS_WHEN_ZERO(TryWriteLock, Unlocked,    WriteLocked, KEEP)
  OP_TOKEN(WriteUnlock,          WriteLocked, Unlocked,    KEEP)
END_ATOMIC_MACHINE
