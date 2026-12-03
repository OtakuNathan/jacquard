---- MODULE FlowControllerWitness ----
EXTENDS FlowController

\* Witness invariant: negated property proving TLC actually reaches the
\* reentrant ABA danger state where actor a1 still holds a stale Locked token
\* while another actor a2 owns a NEW Locked epoch!
NoReentrantAbaSetup ==
  ~(\E a \in Actors, b \in Actors :
      /\ a # b
      /\ owner = b
      /\ state.mode = "Locked"
      /\ tok[a] # NoSnap
      /\ tok[a].mode = "Locked"
      /\ tok[a].payload < state.payload)
====
