// Packed-field branch of the atomic TLA+ emitter. The legacy branch keeps its
// original snapshot shape and epoch/actor abstractions.
#ifndef JACQUARD_EMIT_ATOMIC_FIELDS_TLA_HPP
#define JACQUARD_EMIT_ATOMIC_FIELDS_TLA_HPP

#include <cstdio>
#include <string>

namespace {

template <class SM>
std::string tla_field(typename SM::Field field) {
  return static_cast<std::size_t>(field) == 0 ? "payload"
             : std::string("field_") + SM::field_desc(field).name;
}

template <class SM>
void emit_field_config() {
  for (std::size_t i = 0; i < SM::kNumFields; ++i) {
    const auto field = static_cast<typename SM::Field>(i);
    const auto desc = SM::field_desc(field);
    const unsigned cap = desc.policy == jacquard::AtomicFieldPolicy::Wrapping ? 1 : 2;
    const auto max = SM::field_mask(field);
    unsigned long long bound = max < cap ? static_cast<unsigned long long>(max) : cap;
    if (i == 0 && SM::kInitialPayload > bound) {
      if (desc.policy == jacquard::AtomicFieldPolicy::Wrapping) {
        // Round up to a binary field mask; the initial value fits by construction.
        while (bound < SM::kInitialPayload) bound = (bound << 1) | 1ull;
      } else {
        bound = SM::kInitialPayload;
      }
    }
    std::printf("CONSTANT Max_%s = %llu\n", tla_field<SM>(field).c_str(), bound);
  }
}

template <class SM>
void emit_field_step(const typename SM::OpDesc& op) {
  using jacquard::AtomicFieldGuard;
  using jacquard::AtomicFieldPolicy;
  using jacquard::AtomicOpKind;
  using jacquard::AtomicPayloadOp;
  const char* name = SM::op_name(op.op);
  // Every operator derived from an event name takes a distinct role prefix;
  // the DSL name itself may contain any of our generated suffixes or prefixes.
  std::printf("JQEnabled_%s(s) ==\n  /\\ s.mode = \"%s\"\n", name, SM::state_name(op.from));
  for (const auto& rule : op.rules) {
    if (rule.field == SM::Field::COUNT) break;
    const auto field = tla_field<SM>(rule.field);
    if (rule.guard == AtomicFieldGuard::Zero) std::printf("  /\\ s.%s = 0\n", field.c_str());
    if (rule.guard == AtomicFieldGuard::NonZero) std::printf("  /\\ s.%s > 0\n", field.c_str());
    if (SM::field_desc(rule.field).policy != AtomicFieldPolicy::Checked) continue;
    if (rule.update == AtomicPayloadOp::Inc) {
      std::printf("  /\\ s.%s < Max_%s\n", field.c_str(), field.c_str());
    } else if (rule.update == AtomicPayloadOp::Dec) {
      std::printf("  /\\ s.%s > 0\n", field.c_str());
    }
  }
  std::printf("JQDesired_%s(s) == [s EXCEPT !.mode = \"%s\"", name, SM::state_name(op.to));
  for (const auto& rule : op.rules) {
    if (rule.field == SM::Field::COUNT) break;
    if (rule.update == AtomicPayloadOp::Keep) continue;
    const auto field = tla_field<SM>(rule.field);
    const char sign = rule.update == AtomicPayloadOp::Inc ? '+' : '-';
    if (SM::field_desc(rule.field).policy == AtomicFieldPolicy::Wrapping) {
      std::printf(", !.%s = (@ %c 1) %% (Max_%s + 1)", field.c_str(), sign, field.c_str());
    } else {
      std::printf(", !.%s = @ %c 1", field.c_str(), sign);
    }
  }
  std::printf("]\n");

  if (op.kind == AtomicOpKind::Token) {
    // The saved value is copied on successful use, not synthesized or changed
    // by the replay action. Both call sites apply exactly the same event rules.
    std::printf(R"tla(JQAttempt_%s(a, replay) ==
  LET expected == IF replay THEN saved[a] ELSE tok[a] IN
  /\ pc[a] = "idle"
  /\ expected # NoSnap
  /\ IF JQEnabled_%s(expected) /\ state = expected
     THEN LET desired == JQDesired_%s(expected) IN
          /\ CommitWord(a, desired)
          /\ tok' = IF replay THEN tok ELSE [tok EXCEPT ![a] = NoSnap]
          /\ saved' = IF replay THEN saved ELSE [saved EXCEPT ![a] = expected]
          /\ replay_committed' = (replay_committed \/ replay)
          /\ UNCHANGED <<pc, obs, replay_miss>>
     ELSE /\ replay_miss' = (replay_miss \/
                    (replay /\ expected.mode = "%s" /\ state.mode = expected.mode /\ state # expected))
          /\ UNCHANGED <<state, pc, obs, owner, tok, saved, terminal_commits,
                         lock_overlap, replay_committed>>
JQToken_%s(a) == JQAttempt_%s(a, FALSE)
JQReplay_%s(a) == JQAttempt_%s(a, TRUE)

)tla", name, name, name, SM::state_name(op.from), name, name, name, name);
    return;
  }

  std::printf(R"tla(JQLoad_%s(a) == Load(a, "loaded_%s")
JQCompare_%s(a) ==
  /\ pc[a] = "loaded_%s"
  /\ IF JQEnabled_%s(obs[a])
     THEN IF state = obs[a]
          THEN CommitLoaded(a, JQDesired_%s(obs[a]))
          ELSE Reload(a)
)tla", name, name, name, name, name, name);
  if (op.kind == AtomicOpKind::CasWait) {
    std::printf("     ELSE IF obs[a].mode = \"%s\" THEN Reload(a)\n          ELSE Reject(a)\n\n",
                SM::state_name(op.wait_state));
  } else {
    std::printf("     ELSE Reject(a)\n\n");
  }
}

template <class SM>
void emit_packed_tla() {
  std::printf("\\* GENERATED from %s -- DO NOT EDIT\n---- MODULE %s ----\nEXTENDS Integers\n\n",
              SM_DEF, SM::name());
  std::printf("Actors == {\"a1\", \"a2\"}\nStates == {");
  for (std::size_t i = 0; i < SM::NS; ++i) {
    std::printf("%s\"%s\"", i == 0 ? "" : ", ", SM::state_name(static_cast<typename SM::State>(i)));
  }
  std::printf("}\n");
  emit_state_set<SM>("AllowedTerminals", true);
  emit_state_set<SM>("ExclusiveStates", false);

  std::string domains, none, initial;
  for (std::size_t i = 0; i < SM::kNumFields; ++i) {
    const auto field = static_cast<typename SM::Field>(i);
    const auto s = tla_field<SM>(field);
    std::printf("CONSTANT Max_%s \\* production field: %u bits\n", s.c_str(), SM::field_desc(field).bits);
    domains += ", " + s + ": 0..Max_" + s;
    none += ", " + s + " |-> -1";
    initial += ", " + s + " |-> " + std::to_string(i == 0 ? SM::kInitialPayload : 0);
  }
  std::printf("\nSnapshots == [mode: States%s]\nNoSnap == [mode |-> \"NONE\"%s]\n",
              domains.c_str(), none.c_str());
  std::printf("PcValues == {\"idle\"");
  for (std::size_t i = 0; i < SM::kNumOps; ++i) {
    const auto& op = SM::ops()[i];
    if (op.kind != jacquard::AtomicOpKind::Token) std::printf(", \"loaded_%s\"", SM::op_name(op.op));
  }
  std::printf("}\n\n");

  std::printf(R"tla(VARIABLES state, pc, obs, owner, tok, saved, terminal_commits, lock_overlap,
          replay_committed, replay_miss
vars == <<state, pc, obs, owner, tok, saved, terminal_commits, lock_overlap,
          replay_committed, replay_miss>>

Init ==
  /\ state = [mode |-> "%s"%s]
  /\ pc = [a \in Actors |-> "idle"]
  /\ obs = [a \in Actors |-> NoSnap]
  /\ owner = "NONE"
  /\ tok = [a \in Actors |-> NoSnap]
  /\ saved = [a \in Actors |-> NoSnap]
  /\ terminal_commits = 0
  /\ lock_overlap = FALSE
  /\ replay_committed = FALSE
  /\ replay_miss = FALSE

Load(a, stage) ==
  /\ pc[a] = "idle"
  /\ pc' = [pc EXCEPT ![a] = stage]
  /\ obs' = [obs EXCEPT ![a] = state]
  /\ UNCHANGED <<state, owner, tok, saved, terminal_commits, lock_overlap,
                 replay_committed, replay_miss>>

Reload(a) ==
  /\ obs' = [obs EXCEPT ![a] = state]
  /\ UNCHANGED <<state, pc, owner, tok, saved, terminal_commits, lock_overlap,
                 replay_committed, replay_miss>>

Finish(a) ==
  /\ pc' = [pc EXCEPT ![a] = "idle"]
  /\ obs' = [obs EXCEPT ![a] = NoSnap]

Reject(a) ==
  /\ Finish(a)
  /\ UNCHANGED <<state, owner, tok, saved, terminal_commits, lock_overlap,
                 replay_committed, replay_miss>>

CommitWord(a, desired) ==
  /\ state' = desired
  /\ owner' = IF desired.mode \notin ExclusiveStates THEN "NONE"
              ELSE IF desired.mode = state.mode THEN owner ELSE a
  /\ terminal_commits' = IF desired.mode \in AllowedTerminals /\ state.mode # desired.mode
                        THEN terminal_commits + 1 ELSE terminal_commits
  /\ lock_overlap' = (lock_overlap \/ (desired.mode \in ExclusiveStates /\
                      state.mode # desired.mode /\ owner # "NONE"))

CommitLoaded(a, desired) ==
  /\ CommitWord(a, desired)
  /\ Finish(a)
  /\ tok' = [tok EXCEPT ![a] = desired]
  /\ UNCHANGED <<saved, replay_committed, replay_miss>>

)tla", SM::state_name(SM::kInitial), initial.c_str());

  for (std::size_t i = 0; i < SM::kNumOps; ++i) emit_field_step<SM>(SM::ops()[i]);
  std::printf("Next ==\n");
  for (std::size_t i = 0; i < SM::kNumOps; ++i) {
    const auto& op = SM::ops()[i];
    const char* name = SM::op_name(op.op);
    if (op.kind == jacquard::AtomicOpKind::Token) {
      std::printf("  \\/ \\E a \\in Actors : JQToken_%s(a) \\/ JQReplay_%s(a)\n", name, name);
    } else {
      std::printf("  \\/ \\E a \\in Actors : JQLoad_%s(a) \\/ JQCompare_%s(a)\n", name, name);
    }
  }

  std::printf(R"tla(
TypeOK ==
  /\ state \in Snapshots
  /\ pc \in [Actors -> PcValues]
  /\ obs \in [Actors -> Snapshots \cup {NoSnap}]
  /\ tok \in [Actors -> Snapshots \cup {NoSnap}]
  /\ saved \in [Actors -> Snapshots \cup {NoSnap}]
  /\ owner \in Actors \cup {"NONE"}
  /\ terminal_commits \in 0..1
  /\ lock_overlap \in BOOLEAN
  /\ replay_committed \in BOOLEAN
  /\ replay_miss \in BOOLEAN

TerminalIrreversible == terminal_commits > 0 => state.mode \in AllowedTerminals
TerminalCommitsAtMostOnce == terminal_commits <= 1
ExclusiveOwnerConsistent == (state.mode \in ExclusiveStates) <=> (owner # "NONE")
NoDataRace == ~lock_overlap
NoStaleTokenCommit == ~replay_committed
NoReplayMiss == ~replay_miss
Spec == Init /\ [][Next]_vars
====
)tla");
}

}  // namespace
#endif
