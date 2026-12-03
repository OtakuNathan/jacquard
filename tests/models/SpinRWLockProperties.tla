---- MODULE SpinRWLockProperties ----
EXTENDS SpinRWLock

\* Writer exclusion: while WriteLocked, active reader count MUST be 0.
WriterExcludesReaders ==
  (state.mode = "WriteLocked") => (state.payload = 0)
====
