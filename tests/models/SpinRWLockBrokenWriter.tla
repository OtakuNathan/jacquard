---- MODULE SpinRWLockBrokenWriter ----
EXTENDS SpinRWLock

\* Mutant: TryWriteLock omits its readers = 0 guard. Keep the generated
\* packed update and compare against the same observed snapshot.
BrokenTryWriteLock_CAS(a) ==
  /\ pc[a] = "loaded_TryWriteLock"
  /\ IF obs[a].mode = "Unlocked"
     THEN IF state = obs[a]
          THEN CommitLoaded(a, JQDesired_TryWriteLock(obs[a]))
          ELSE Reload(a)
     ELSE Reject(a)

WriterExcludesReaders ==
  (state.mode = "WriteLocked") => (state.payload = 0)

BrokenNext ==
  \/ Next
  \/ \E a \in Actors : BrokenTryWriteLock_CAS(a)

BrokenSpec == Init /\ [][BrokenNext]_vars
====
