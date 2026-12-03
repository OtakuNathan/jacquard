---- MODULE FlowControllerBrokenUnlock ----
EXTENDS FlowController

\* Mutant: an unsafe Unlock that checks only state.mode = "Locked" and ignores
\* the token's epoch. Under reentrant ClaimLock + re-Lock, the stale outer
\* guard's Unlock commits while another actor owns the new Locked epoch!
BrokenUnlock(a) ==
  /\ pc[a] = "idle"
  /\ tok[a] # NoSnap
  /\ tok[a].mode = "Locked"
  /\ IF state.mode = "Locked" /\ state.payload < MaxPayload
     THEN /\ state' = [mode |-> "None", payload |-> state.payload + 1]
          /\ tok' = [tok EXCEPT ![a] = NoSnap]
          /\ owner' = "NONE"
          /\ stale_commits' = IF owner # a THEN 1 ELSE stale_commits
          /\ UNCHANGED <<pc, obs, terminal_commits, lock_overlap>>
     ELSE /\ tok' = [tok EXCEPT ![a] = NoSnap]
          /\ UNCHANGED <<state, pc, obs, owner, terminal_commits, stale_commits, lock_overlap>>

BrokenNext ==
  \/ \E a \in Actors : Lock_Load(a)
  \/ \E a \in Actors : Lock_CAS(a)
  \/ \E a \in Actors, holder \in Actors : ClaimLock(a, holder)
  \/ \E a \in Actors : BrokenUnlock(a)
  \/ \E a \in Actors : CancelSoft_Load(a)
  \/ \E a \in Actors : CancelSoft_CAS(a)
  \/ \E a \in Actors : CancelHard_Load(a)
  \/ \E a \in Actors : CancelHard_CAS(a)

BrokenSpec == Init /\ [][BrokenNext]_vars
====
