// Single-word reader/writer spin lock. The reader count is checked; a writer
// changes mode and advances the generation together, only at zero readers.
// Preserve the acquisition result's token for WriteUnlock. A retained token
// can compare equal again after a full generation cycle.
BEGIN_ATOMIC_MACHINE(SpinRWLock, std::size_t)
  STATE(Unlocked)
  STATE(WriteLocked)

  FIELD(readers, (kWordBits >= 64 ? 16u : 8u), Checked)
  FIELD(generation, kWordBits - kStateBits - (kWordBits >= 64 ? 16u : 8u), Wrapping)
  INIT(Unlocked)
  EXCLUSIVE(WriteLocked)

  OP_FIELDS_WAIT(ReadLock, Unlocked, Unlocked, WriteLocked,
                 FIELD_RULE(readers, Any, Inc))
  OP_FIELDS(ReadUnlock, Unlocked, Unlocked, FIELD_RULE(readers, Any, Dec))
  OP_FIELDS(TryWriteLock, Unlocked, WriteLocked,
            FIELD_RULE(readers, Zero, Keep), FIELD_RULE(generation, Any, Inc))
  OP_FIELDS_TOKEN(WriteUnlock, WriteLocked, Unlocked, FIELD_RULE(readers, Any, Keep))
END_ATOMIC_MACHINE
