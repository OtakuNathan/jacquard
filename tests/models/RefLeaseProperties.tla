---- MODULE RefLeaseProperties ----
EXTENDS RefLease

\* An Alive lease must always hold at least 1 reference, and a Dead lease
\* must always hold 0 references (no zero-refcount resurrection possible).
AliveHasPositiveRefs ==
  /\ (state.mode = "Alive") <=> (state.payload > 0)
  /\ (state.mode = "Dead") <=> (state.payload = 0)
====
