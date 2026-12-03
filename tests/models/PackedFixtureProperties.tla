---- MODULE PackedFixtureProperties ----
EXTENDS PackedFixture

\* Independent correspondence checks: a Claim changes all three components
\* together and only starts with a positive count. No other event may move
\* the stamp; Add must preserve both the mode and stamp at its checked limit.
WordStep ==
  IF state.mode = "Open" /\ state'.mode = "Held"
  THEN /\ state.payload > 0
       /\ state'.payload = state.payload - 1
       /\ state'.field_stamp = (state.field_stamp + 1) % 2
  ELSE /\ state'.field_stamp = state.field_stamp
       /\ IF state'.payload # state.payload
          THEN /\ state.mode = "Open" /\ state'.mode = "Open"
               /\ state.payload < 3 /\ state'.payload = state.payload + 1
          ELSE TRUE

WordCorrespondence == [][WordStep]_state
====
