---- MODULE SpinRWLockBeforeCycle ----
EXTENDS SpinRWLockProperties

\* A saved writer token was acquired at claim 1 or later. With at most one
\* modulus worth of total claims, no saved token can survive a full cycle
\* of subsequent claims. The generated increments still wrap normally.
VARIABLE claims

PreWrapNext ==
  /\ Next
  /\ IF state.mode = "Unlocked" /\ state'.mode = "WriteLocked"
     THEN /\ claims < Max_field_generation + 1
          /\ claims' = claims + 1
     ELSE UNCHANGED claims

PreWrapSpec ==
  /\ Init /\ claims = 0
  /\ [][PreWrapNext]_<<vars, claims>>
====
