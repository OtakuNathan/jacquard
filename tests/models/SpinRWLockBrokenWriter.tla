---- MODULE SpinRWLockBrokenWriter ----
EXTENDS SpinRWLock

\* Mutant: TryWriteLock omits the obs[a].payload = 0 guard, allowing a writer
\* to enter WriteLocked while active readers still hold the lock!
BrokenTryWriteLock_CAS(a) ==
  /\ pc[a] = "loaded_TryWriteLock"
  /\ IF obs[a].mode = "Unlocked" /\ state = obs[a]
     THEN LET nextState == [mode |-> "WriteLocked", payload |-> obs[a].payload] IN
          /\ state' = nextState
          /\ pc' = [pc EXCEPT ![a] = "idle"]
          /\ obs' = [obs EXCEPT ![a] = NoSnap]
          /\ owner' = a
          /\ tok' = [tok EXCEPT ![a] = nextState]
          /\ lock_overlap' = (lock_overlap \/ owner # "NONE")
          /\ UNCHANGED <<terminal_commits, stale_commits>>
     ELSE /\ pc' = [pc EXCEPT ![a] = "idle"]
          /\ obs' = [obs EXCEPT ![a] = NoSnap]
          /\ UNCHANGED <<state, owner, tok, terminal_commits, stale_commits, lock_overlap>>

WriterExcludesReaders ==
  (state.mode = "WriteLocked") => (state.payload = 0)

BrokenNext ==
  \/ \E a \in Actors : ReadLock_Load(a)
  \/ \E a \in Actors : ReadLock_CAS(a)
  \/ \E a \in Actors : ReadUnlock_Load(a)
  \/ \E a \in Actors : ReadUnlock_CAS(a)
  \/ \E a \in Actors : TryWriteLock_Load(a)
  \/ \E a \in Actors : BrokenTryWriteLock_CAS(a)
  \/ \E a \in Actors : WriteUnlock(a)

BrokenSpec == Init /\ [][BrokenNext]_vars
====
