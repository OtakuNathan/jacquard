// Generate a concurrent multi-actor TLA+ module and TLC configuration from an
// atomic machine SM_DEF.
//   emit_atomic_tla       > spec/<Name>.tla
//   emit_atomic_tla cfg   > spec/<Name>.cfg
//   emit_atomic_tla name  prints the module name for build tooling.
//
// Every CAS/Any/DecTo/FromAny op is modeled as a two-step interleaving
// (Load -> CAS, with contention reload and optional spin-wait).
// OP_TOKEN models exact-word anti-ABA CAS with explicit actor-held tokens and
// lock handoff (including stale-token release attempts after reentrant claim).

#include <cstddef>
#include <cstdio>
#include <cstring>

#define JACQUARD_KEEP_MACROS
#include "jacquard/atomic_machine.hpp"

namespace {

template <class SM>
void emit_field_config();

template <class SM>
void emit_cfg() {
  if (SM::kNumFields != 0) emit_field_config<SM>();
  std::printf("SPECIFICATION Spec\n");
  std::printf("INVARIANT TypeOK\n");
  if (SM::has_terminals()) {
    std::printf("INVARIANT TerminalIrreversible\n");
    std::printf("INVARIANT TerminalCommitsAtMostOnce\n");
  }
  if (SM::has_exclusives()) {
    std::printf("INVARIANT ExclusiveOwnerConsistent\n");
    std::printf("INVARIANT NoDataRace\n");
  }
  // A packed generation can wrap; a global no-replay invariant would be false.
  if (SM::kNumFields == 0 && SM::has_token_ops()) {
    std::printf("INVARIANT NoStaleTokenCommit\n");
  }
  std::printf(
      "\\* Concurrent protocols with terminal states or bounded epochs may reach\n"
      "\\* quiescent states intentionally; safety invariants guard correctness.\n"
      "CHECK_DEADLOCK FALSE\n");
}

template <class SM>
void emit_state_set(const char* name, bool terminals) {
  std::printf("%s == {", name);
  bool first = true;
  auto emit_one = [&](typename SM::State s) {
    std::printf("%s\"%s\"", first ? "" : ", ", SM::state_name(s));
    first = false;
  };
  if (terminals) {
    SM::for_each_terminal(emit_one);
  } else {
    SM::for_each_exclusive(emit_one);
  }
  std::printf("}\n");
}

}  // namespace

#include "emit_atomic_fields_tla.hpp"

namespace {

template <class SM>
void emit_atomic_tla() {
  const bool has_payload = SM::kPayloadKind != jacquard::AtomicPayloadKind::None;
  const bool is_epoch = SM::kPayloadKind == jacquard::AtomicPayloadKind::Epoch;
  const bool is_counter = SM::kPayloadKind == jacquard::AtomicPayloadKind::Counter;
  const bool has_excl = SM::has_exclusives();
  const unsigned long long init_p =
      static_cast<unsigned long long>(SM::kInitialPayload);
  const unsigned long long max_payload =
      !has_payload ? 0ull
                   : (is_epoch ? (init_p + 4ull)
                               : (init_p >= 2ull ? init_p + 1ull : 2ull));
  const int actor_count = (has_excl && SM::has_token_ops() && is_epoch) ? 3 : 2;

  std::printf("\\* GENERATED from %s -- DO NOT EDIT\n", SM_DEF);
  std::printf("\\* Concurrent multi-actor single-word CAS model for %s.\n",
              SM::name());
  std::printf("\\* Extend %s in a separate module for custom properties or mutants.\n",
              SM::name());
  std::printf("---- MODULE %s ----\n", SM::name());
  std::printf("EXTENDS Integers\n\n");

  std::printf(
      "VARIABLES state, pc, obs, owner, tok, terminal_commits, stale_commits, "
      "lock_overlap\n\n");
  std::printf(
      "vars == <<state, pc, obs, owner, tok, terminal_commits, stale_commits, "
      "lock_overlap>>\n\n");

  std::printf("Actors == {");
  for (int i = 1; i <= actor_count; ++i) {
    std::printf("%s\"a%d\"", i == 1 ? "" : ", ", i);
  }
  std::printf("}\n");

  std::printf("MaxPayload == %llu\n", max_payload);
  std::printf("States == {");
  for (std::size_t s = 0; s < SM::NS; ++s) {
    std::printf("%s\"%s\"", s == 0 ? "" : ", ",
                SM::state_name(static_cast<typename SM::State>(s)));
  }
  std::printf("}\n");
  emit_state_set<SM>("AllowedTerminals", true);
  emit_state_set<SM>("ExclusiveStates", false);

  std::printf("Snapshots == [mode: States, payload: 0..MaxPayload]\n");
  std::printf("NoSnap == [mode |-> \"NONE\", payload |-> -1]\n\n");

  std::printf("PcValues == {\"idle\"");
  const typename SM::OpDesc* ops = SM::ops();
  for (std::size_t i = 0; i < SM::kNumOps; ++i) {
    if (ops[i].kind != jacquard::AtomicOpKind::Token) {
      std::printf(", \"loaded_%s\"", SM::op_name(ops[i].op));
    }
  }
  std::printf("}\n\n");

  std::printf(
      "Init ==\n"
      "  /\\ state = [mode |-> \"%s\", payload |-> %llu]\n"
      "  /\\ pc = [a \\in Actors |-> \"idle\"]\n"
      "  /\\ obs = [a \\in Actors |-> NoSnap]\n"
      "  /\\ owner = \"NONE\"\n"
      "  /\\ tok = [a \\in Actors |-> NoSnap]\n"
      "  /\\ terminal_commits = 0\n"
      "  /\\ stale_commits = 0\n"
      "  /\\ lock_overlap = FALSE\n\n",
      SM::state_name(SM::kInitial), init_p);

  for (std::size_t i = 0; i < SM::kNumOps; ++i) {
    const auto& d = ops[i];
    const char* op_str = SM::op_name(d.op);

    if (d.kind == jacquard::AtomicOpKind::Cas ||
        d.kind == jacquard::AtomicOpKind::CasWait ||
        d.kind == jacquard::AtomicOpKind::CasWhenZero ||
        d.kind == jacquard::AtomicOpKind::CasWhenNonZero) {
      const char* from_str = SM::state_name(d.from);
      const char* to_str = SM::state_name(d.to);
      const bool to_excl = SM::is_exclusive(d.to);
      const bool enters_term =
          SM::is_terminal(d.to) && !SM::is_terminal(d.from);
      const bool is_wait = (d.kind == jacquard::AtomicOpKind::CasWait);

      const char* extra_guard = "TRUE";
      if (d.kind == jacquard::AtomicOpKind::CasWhenZero) {
        extra_guard = "obs[a].payload = 0";
      } else if (d.kind == jacquard::AtomicOpKind::CasWhenNonZero) {
        extra_guard = "obs[a].payload > 0";
      }

      // Load step
      std::printf("%s_Load(a) ==\n", op_str);
      std::printf("  /\\ pc[a] = \"idle\"\n");
      if (to_excl) {
        std::printf("  /\\ tok[a] = NoSnap\n");
      }
      std::printf("  /\\ pc' = [pc EXCEPT ![a] = \"loaded_%s\"]\n", op_str);
      std::printf("  /\\ obs' = [obs EXCEPT ![a] = state]\n");
      std::printf(
          "  /\\ UNCHANGED <<state, owner, tok, terminal_commits, "
          "stale_commits, lock_overlap>>\n\n");

      // CAS step
      const char* p_guard = "TRUE";
      const char* p_next = "obs[a].payload";
      if (d.payload_op == jacquard::AtomicPayloadOp::Inc) {
        p_guard = "obs[a].payload < MaxPayload";
        p_next = "obs[a].payload + 1";
      } else if (d.payload_op == jacquard::AtomicPayloadOp::Dec) {
        p_guard = "obs[a].payload > 0";
        p_next = "obs[a].payload - 1";
      } else if (is_epoch && to_excl) {
        p_guard = "obs[a].payload < MaxPayload";
      }

      std::printf("%s_CAS(a) ==\n", op_str);
      std::printf("  /\\ pc[a] = \"loaded_%s\"\n", op_str);
      std::printf("  /\\ IF obs[a].mode = \"%s\" /\\ (%s) /\\ state = obs[a]\n",
                  from_str, extra_guard);
      std::printf("     THEN IF %s\n", p_guard);
      std::printf("          THEN LET nextState == [mode |-> \"%s\", payload |-> %s] IN\n",
                  to_str, p_next);
      std::printf("               /\\ state' = nextState\n");
      std::printf("               /\\ pc' = [pc EXCEPT ![a] = \"idle\"]\n");
      std::printf("               /\\ obs' = [obs EXCEPT ![a] = NoSnap]\n");
      if (to_excl) {
        std::printf("               /\\ owner' = a\n");
        std::printf("               /\\ tok' = [tok EXCEPT ![a] = nextState]\n");
        std::printf("               /\\ lock_overlap' = (lock_overlap \\/ owner # \"NONE\")\n");
        std::printf("               /\\ UNCHANGED <<terminal_commits, stale_commits>>\n");
      } else if (enters_term) {
        std::printf("               /\\ terminal_commits' = terminal_commits + 1\n");
        std::printf("               /\\ lock_overlap' = (lock_overlap \\/ owner # \"NONE\")\n");
        std::printf("               /\\ UNCHANGED <<owner, tok, stale_commits>>\n");
      } else {
        std::printf(
            "               /\\ UNCHANGED <<owner, tok, terminal_commits, "
            "stale_commits, lock_overlap>>\n");
      }
      std::printf("          ELSE /\\ pc' = [pc EXCEPT ![a] = \"idle\"]\n");
      std::printf("               /\\ obs' = [obs EXCEPT ![a] = NoSnap]\n");
      std::printf(
          "               /\\ UNCHANGED <<state, owner, tok, terminal_commits, "
          "stale_commits, lock_overlap>>\n");

      std::printf("     ELSE IF obs[a].mode = \"%s\" /\\ (%s) /\\ state # obs[a]\n",
                  from_str, extra_guard);
      std::printf("          THEN /\\ obs' = [obs EXCEPT ![a] = state]\n");
      std::printf(
          "               /\\ UNCHANGED <<state, pc, owner, tok, "
          "terminal_commits, stale_commits, lock_overlap>>\n");
      if (is_wait) {
        std::printf("          ELSE IF obs[a].mode = \"%s\"\n",
                    SM::state_name(d.wait_state));
        std::printf("               THEN /\\ obs' = [obs EXCEPT ![a] = state]\n");
        std::printf(
            "                    /\\ UNCHANGED <<state, pc, owner, tok, "
            "terminal_commits, stale_commits, lock_overlap>>\n");
        std::printf("               ELSE /\\ pc' = [pc EXCEPT ![a] = \"idle\"]\n");
        std::printf("                    /\\ obs' = [obs EXCEPT ![a] = NoSnap]\n");
        std::printf(
            "                    /\\ UNCHANGED <<state, owner, tok, "
            "terminal_commits, stale_commits, lock_overlap>>\n\n");
      } else {
        std::printf("          ELSE /\\ pc' = [pc EXCEPT ![a] = \"idle\"]\n");
        std::printf("               /\\ obs' = [obs EXCEPT ![a] = NoSnap]\n");
        std::printf(
            "               /\\ UNCHANGED <<state, owner, tok, terminal_commits, "
            "stale_commits, lock_overlap>>\n\n");
      }
    } else if (d.kind == jacquard::AtomicOpKind::DecTo) {
      const char* from_str = SM::state_name(d.from);
      const char* zero_str = SM::state_name(d.to);
      const bool enters_term =
          SM::is_terminal(d.to) && !SM::is_terminal(d.from);

      std::printf("%s_Load(a) ==\n", op_str);
      std::printf("  /\\ pc[a] = \"idle\"\n");
      std::printf("  /\\ pc' = [pc EXCEPT ![a] = \"loaded_%s\"]\n", op_str);
      std::printf("  /\\ obs' = [obs EXCEPT ![a] = state]\n");
      std::printf(
          "  /\\ UNCHANGED <<state, owner, tok, terminal_commits, "
          "stale_commits, lock_overlap>>\n\n");

      std::printf("%s_CAS(a) ==\n", op_str);
      std::printf("  /\\ pc[a] = \"loaded_%s\"\n", op_str);
      std::printf("  /\\ IF obs[a].mode = \"%s\" /\\ obs[a].payload > 0 /\\ state = obs[a]\n",
                  from_str);
      std::printf("     THEN IF obs[a].payload = 1\n");
      std::printf("          THEN /\\ state' = [mode |-> \"%s\", payload |-> 0]\n",
                  zero_str);
      std::printf("               /\\ pc' = [pc EXCEPT ![a] = \"idle\"]\n");
      std::printf("               /\\ obs' = [obs EXCEPT ![a] = NoSnap]\n");
      if (enters_term) {
        std::printf("               /\\ terminal_commits' = terminal_commits + 1\n");
        std::printf("               /\\ lock_overlap' = (lock_overlap \\/ owner # \"NONE\")\n");
        std::printf("               /\\ UNCHANGED <<owner, tok, stale_commits>>\n");
      } else {
        std::printf(
            "               /\\ UNCHANGED <<owner, tok, terminal_commits, "
            "stale_commits, lock_overlap>>\n");
      }
      std::printf("          ELSE /\\ state' = [mode |-> \"%s\", payload |-> obs[a].payload - 1]\n",
                  from_str);
      std::printf("               /\\ pc' = [pc EXCEPT ![a] = \"idle\"]\n");
      std::printf("               /\\ obs' = [obs EXCEPT ![a] = NoSnap]\n");
      std::printf(
          "               /\\ UNCHANGED <<owner, tok, terminal_commits, "
          "stale_commits, lock_overlap>>\n");
      std::printf("     ELSE IF obs[a].mode = \"%s\" /\\ obs[a].payload > 0 /\\ state # obs[a]\n",
                  from_str);
      std::printf("          THEN /\\ obs' = [obs EXCEPT ![a] = state]\n");
      std::printf(
          "               /\\ UNCHANGED <<state, pc, owner, tok, "
          "terminal_commits, stale_commits, lock_overlap>>\n");
      std::printf("          ELSE /\\ pc' = [pc EXCEPT ![a] = \"idle\"]\n");
      std::printf("               /\\ obs' = [obs EXCEPT ![a] = NoSnap]\n");
      std::printf(
          "               /\\ UNCHANGED <<state, owner, tok, terminal_commits, "
          "stale_commits, lock_overlap>>\n\n");
    } else if (d.kind == jacquard::AtomicOpKind::CasFromAny ||
               d.kind == jacquard::AtomicOpKind::CasFromAnyWait) {
      const char* to_str = SM::state_name(d.to);
      const bool to_excl = SM::is_exclusive(d.to);
      const bool to_term = SM::is_terminal(d.to);
      const bool is_wait = (d.kind == jacquard::AtomicOpKind::CasFromAnyWait);

      const char* p_guard = "TRUE";
      const char* p_next = "obs[a].payload";
      if (d.payload_op == jacquard::AtomicPayloadOp::Inc) {
        p_guard = "obs[a].payload < MaxPayload";
        p_next = "obs[a].payload + 1";
      } else if (d.payload_op == jacquard::AtomicPayloadOp::Dec) {
        p_guard = "obs[a].payload > 0";
        p_next = "obs[a].payload - 1";
      } else if (is_epoch && to_excl) {
        p_guard = "obs[a].payload < MaxPayload";
      }

      std::printf("%s_Load(a) ==\n", op_str);
      std::printf("  /\\ pc[a] = \"idle\"\n");
      if (to_excl) {
        std::printf("  /\\ tok[a] = NoSnap\n");
      }
      std::printf("  /\\ pc' = [pc EXCEPT ![a] = \"loaded_%s\"]\n", op_str);
      std::printf("  /\\ obs' = [obs EXCEPT ![a] = state]\n");
      std::printf(
          "  /\\ UNCHANGED <<state, owner, tok, terminal_commits, "
          "stale_commits, lock_overlap>>\n\n");

      std::printf("%s_CAS(a) ==\n", op_str);
      std::printf("  /\\ pc[a] = \"loaded_%s\"\n", op_str);
      std::printf(
          "  /\\ LET eligible == obs[a].mode \\notin AllowedTerminals /\\ "
          "obs[a].mode \\notin ExclusiveStates /\\ obs[a].mode # \"%s\" IN\n",
          to_str);
      std::printf("     IF eligible /\\ state = obs[a]\n");
      std::printf("     THEN IF %s\n", p_guard);
      std::printf("          THEN LET nextState == [mode |-> \"%s\", payload |-> %s] IN\n",
                  to_str, p_next);
      std::printf("               /\\ state' = nextState\n");
      std::printf("               /\\ pc' = [pc EXCEPT ![a] = \"idle\"]\n");
      std::printf("               /\\ obs' = [obs EXCEPT ![a] = NoSnap]\n");
      if (to_excl) {
        std::printf("               /\\ owner' = a\n");
        std::printf("               /\\ tok' = [tok EXCEPT ![a] = nextState]\n");
        std::printf("               /\\ lock_overlap' = (lock_overlap \\/ owner # \"NONE\")\n");
        std::printf("               /\\ UNCHANGED <<terminal_commits, stale_commits>>\n");
      } else if (to_term) {
        std::printf("               /\\ terminal_commits' = terminal_commits + 1\n");
        std::printf("               /\\ lock_overlap' = (lock_overlap \\/ owner # \"NONE\")\n");
        std::printf("               /\\ UNCHANGED <<owner, tok, stale_commits>>\n");
      } else {
        std::printf(
            "               /\\ UNCHANGED <<owner, tok, terminal_commits, "
            "stale_commits, lock_overlap>>\n");
      }
      std::printf("          ELSE /\\ pc' = [pc EXCEPT ![a] = \"idle\"]\n");
      std::printf("               /\\ obs' = [obs EXCEPT ![a] = NoSnap]\n");
      std::printf(
          "               /\\ UNCHANGED <<state, owner, tok, terminal_commits, "
          "stale_commits, lock_overlap>>\n");
      std::printf("     ELSE IF eligible /\\ state # obs[a]\n");
      std::printf("          THEN /\\ obs' = [obs EXCEPT ![a] = state]\n");
      std::printf(
          "               /\\ UNCHANGED <<state, pc, owner, tok, "
          "terminal_commits, stale_commits, lock_overlap>>\n");
      if (is_wait) {
        std::printf("          ELSE IF obs[a].mode \\in ExclusiveStates\n");
        std::printf("               THEN /\\ obs' = [obs EXCEPT ![a] = state]\n");
        std::printf(
            "                    /\\ UNCHANGED <<state, pc, owner, tok, "
            "terminal_commits, stale_commits, lock_overlap>>\n");
        std::printf("               ELSE /\\ pc' = [pc EXCEPT ![a] = \"idle\"]\n");
        std::printf("                    /\\ obs' = [obs EXCEPT ![a] = NoSnap]\n");
        std::printf(
            "                    /\\ UNCHANGED <<state, owner, tok, "
            "terminal_commits, stale_commits, lock_overlap>>\n\n");
      } else {
        std::printf("          ELSE /\\ pc' = [pc EXCEPT ![a] = \"idle\"]\n");
        std::printf("               /\\ obs' = [obs EXCEPT ![a] = NoSnap]\n");
        std::printf(
            "               /\\ UNCHANGED <<state, owner, tok, terminal_commits, "
            "stale_commits, lock_overlap>>\n\n");
      }
    } else if (d.kind == jacquard::AtomicOpKind::Any) {
      const char* p_guard =
          (d.payload_op == jacquard::AtomicPayloadOp::Inc)
              ? "obs[a].payload < MaxPayload"
              : "obs[a].payload > 0";
      const char* p_next =
          (d.payload_op == jacquard::AtomicPayloadOp::Inc)
              ? "obs[a].payload + 1"
              : "obs[a].payload - 1";

      std::printf("%s_Load(a) ==\n", op_str);
      std::printf("  /\\ pc[a] = \"idle\"\n");
      std::printf("  /\\ pc' = [pc EXCEPT ![a] = \"loaded_%s\"]\n", op_str);
      std::printf("  /\\ obs' = [obs EXCEPT ![a] = state]\n");
      std::printf(
          "  /\\ UNCHANGED <<state, owner, tok, terminal_commits, "
          "stale_commits, lock_overlap>>\n\n");

      std::printf("%s_CAS(a) ==\n", op_str);
      std::printf("  /\\ pc[a] = \"loaded_%s\"\n", op_str);
      std::printf("  /\\ IF state = obs[a]\n");
      std::printf("     THEN IF %s\n", p_guard);
      std::printf("          THEN /\\ state' = [mode |-> obs[a].mode, payload |-> %s]\n",
                  p_next);
      std::printf("               /\\ pc' = [pc EXCEPT ![a] = \"idle\"]\n");
      std::printf("               /\\ obs' = [obs EXCEPT ![a] = NoSnap]\n");
      std::printf(
          "               /\\ UNCHANGED <<owner, tok, terminal_commits, "
          "stale_commits, lock_overlap>>\n");
      std::printf("          ELSE /\\ pc' = [pc EXCEPT ![a] = \"idle\"]\n");
      std::printf("               /\\ obs' = [obs EXCEPT ![a] = NoSnap]\n");
      std::printf(
          "               /\\ UNCHANGED <<state, owner, tok, terminal_commits, "
          "stale_commits, lock_overlap>>\n");
      std::printf("     ELSE /\\ obs' = [obs EXCEPT ![a] = state]\n");
      std::printf(
          "          /\\ UNCHANGED <<state, pc, owner, tok, terminal_commits, "
          "stale_commits, lock_overlap>>\n\n");
    } else if (d.kind == jacquard::AtomicOpKind::Token) {
      const char* from_str = SM::state_name(d.from);
      const char* to_str = SM::state_name(d.to);
      const bool from_excl = SM::is_exclusive(d.from);
      const bool to_excl = SM::is_exclusive(d.to);
      const bool enters_term =
          SM::is_terminal(d.to) && !SM::is_terminal(d.from);

      if (to_excl) {
        const char* p_guard = "TRUE";
        const char* p_next = "tok[holder].payload";
        if (d.payload_op == jacquard::AtomicPayloadOp::Inc) {
          p_guard = is_epoch ? "tok[holder].payload + 1 < MaxPayload"
                             : "tok[holder].payload < MaxPayload";
          p_next = "tok[holder].payload + 1";
        } else if (d.payload_op == jacquard::AtomicPayloadOp::Dec) {
          p_guard = "tok[holder].payload > 0";
          p_next = "tok[holder].payload - 1";
        }

        std::printf("%s(a, holder) ==\n", op_str);
        std::printf("  /\\ a # holder\n");
        std::printf("  /\\ pc[a] = \"idle\"\n");
        std::printf("  /\\ tok[a] = NoSnap\n");
        std::printf("  /\\ tok[holder] # NoSnap\n");
        std::printf("  /\\ tok[holder].mode = \"%s\"\n", from_str);
        std::printf("  /\\ state = tok[holder]\n");
        std::printf("  /\\ %s\n", p_guard);
        std::printf("  /\\ LET nextState == [mode |-> \"%s\", payload |-> %s] IN\n",
                    to_str, p_next);
        std::printf("     /\\ state' = nextState\n");
        std::printf("     /\\ owner' = a\n");
        std::printf("     /\\ tok' = [tok EXCEPT ![a] = nextState]\n");
        if (from_excl) {
          std::printf("     /\\ stale_commits' = IF owner # holder THEN 1 ELSE stale_commits\n");
        } else {
          std::printf("     /\\ UNCHANGED stale_commits\n");
        }
        std::printf(
            "     /\\ UNCHANGED <<pc, obs, terminal_commits, lock_overlap>>\n\n");
      } else {
        const char* p_guard = "TRUE";
        const char* p_next = "tok[a].payload";
        if (d.payload_op == jacquard::AtomicPayloadOp::Inc) {
          p_guard = "tok[a].payload < MaxPayload";
          p_next = "tok[a].payload + 1";
        } else if (d.payload_op == jacquard::AtomicPayloadOp::Dec) {
          p_guard = "tok[a].payload > 0";
          p_next = "tok[a].payload - 1";
        }

        std::printf("%s(a) ==\n", op_str);
        std::printf("  /\\ pc[a] = \"idle\"\n");
        std::printf("  /\\ tok[a] # NoSnap\n");
        std::printf("  /\\ tok[a].mode = \"%s\"\n", from_str);
        std::printf("  /\\ IF state = tok[a] /\\ (%s)\n", p_guard);
        std::printf("     THEN /\\ state' = [mode |-> \"%s\", payload |-> %s]\n",
                    to_str, p_next);
        std::printf("          /\\ tok' = [tok EXCEPT ![a] = NoSnap]\n");
        if (from_excl) {
          std::printf("          /\\ owner' = \"NONE\"\n");
          std::printf("          /\\ stale_commits' = IF owner # a THEN 1 ELSE stale_commits\n");
        } else {
          std::printf("          /\\ UNCHANGED <<owner, stale_commits>>\n");
        }
        if (enters_term) {
          std::printf("          /\\ terminal_commits' = terminal_commits + 1\n");
        } else {
          std::printf("          /\\ UNCHANGED terminal_commits\n");
        }
        std::printf("          /\\ UNCHANGED <<pc, obs, lock_overlap>>\n");
        std::printf("     ELSE /\\ state # tok[a]\n");
        std::printf("          /\\ tok' = [tok EXCEPT ![a] = NoSnap]\n");
        std::printf(
            "          /\\ UNCHANGED <<state, pc, obs, owner, terminal_commits, "
            "stale_commits, lock_overlap>>\n\n");
      }
    }
  }

  std::printf("Next ==\n");
  for (std::size_t i = 0; i < SM::kNumOps; ++i) {
    const auto& d = ops[i];
    const char* op_str = SM::op_name(d.op);
    if (d.kind == jacquard::AtomicOpKind::Token) {
      if (SM::is_exclusive(d.to)) {
        std::printf("  \\/ \\E a \\in Actors, holder \\in Actors : %s(a, holder)\n",
                    op_str);
      } else {
        std::printf("  \\/ \\E a \\in Actors : %s(a)\n", op_str);
      }
    } else {
      std::printf("  \\/ \\E a \\in Actors : %s_Load(a)\n", op_str);
      std::printf("  \\/ \\E a \\in Actors : %s_CAS(a)\n", op_str);
    }
  }
  std::printf("\n");

  std::printf(
      "TypeOK ==\n"
      "  /\\ state \\in Snapshots\n"
      "  /\\ pc \\in [Actors -> PcValues]\n"
      "  /\\ obs \\in [Actors -> Snapshots \\cup {NoSnap}]\n"
      "  /\\ owner \\in Actors \\cup {\"NONE\"}\n"
      "  /\\ tok \\in [Actors -> Snapshots \\cup {NoSnap}]\n"
      "  /\\ terminal_commits \\in 0..3\n"
      "  /\\ stale_commits \\in 0..1\n"
      "  /\\ lock_overlap \\in BOOLEAN\n\n");

  std::printf(
      "TerminalIrreversible ==\n"
      "  terminal_commits > 0 => state.mode \\in AllowedTerminals\n\n");

  std::printf(
      "TerminalCommitsAtMostOnce ==\n"
      "  terminal_commits <= 1\n\n");

  std::printf(
      "ExclusiveOwnerConsistent ==\n"
      "  (state.mode \\in ExclusiveStates) <=> (owner # \"NONE\")\n\n");

  std::printf("NoDataRace == ~lock_overlap\n\n");
  std::printf("NoStaleTokenCommit == stale_commits = 0\n\n");
  if (is_counter) {
    std::printf("CounterNonNegative == state.payload >= 0\n\n");
  }

  std::printf("Spec == Init /\\ [][Next]_vars\n");
  std::printf("====\n");
}

template <class Target>
int run_emitter(int argc, char** argv) {
  if (argc > 1 && std::strcmp(argv[1], "name") == 0) {
    std::printf("%s\n", Target::name());
    return 0;
  }
  if (argc > 1 && std::strcmp(argv[1], "cfg") == 0) {
    emit_cfg<Target>();
    return 0;
  }
  if (Target::kNumFields != 0) {
    emit_packed_tla<Target>();
  } else {
    emit_atomic_tla<Target>();
  }
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
#define BEGIN_ATOMIC_MACHINE(Name, WordType) \
  return run_emitter<jacquard::Name>(argc, argv);
#define STATE(S)
#define EPOCH(F)
#define COUNTER(F)
#define FIELD(F, Bits, Policy)
#define OP_FIELDS(OpName, F, T, ...)
#define OP_FIELDS_WAIT(OpName, F, T, W, ...)
#define OP_FIELDS_TOKEN(OpName, F, T, ...)
#define INIT(S)
#define INIT_PAYLOAD(N)
#define TERMINAL(S)
#define EXCLUSIVE(S)
#define OP_CAS(OpName, F, T, P)
#define OP_CAS_WAIT(OpName, F, T, P, W)
#define OP_CAS_WHEN_ZERO(OpName, F, T, P)
#define OP_CAS_WHEN_NONZERO(OpName, F, T, P)
#define OP_DEC_TO(OpName, F, Z)
#define OP_CAS_FROM_ANY(OpName, T, P)
#define OP_CAS_FROM_ANY_WAIT(OpName, T, P)
#define OP_ANY(OpName, P)
#define OP_TOKEN(OpName, F, T, P)
#define END_ATOMIC_MACHINE
#include SM_DEF
#undef BEGIN_ATOMIC_MACHINE
#undef STATE
#undef EPOCH
#undef COUNTER
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef INIT
#undef INIT_PAYLOAD
#undef TERMINAL
#undef EXCLUSIVE
#undef OP_CAS
#undef OP_CAS_WAIT
#undef OP_CAS_WHEN_ZERO
#undef OP_CAS_WHEN_NONZERO
#undef OP_DEC_TO
#undef OP_CAS_FROM_ANY
#undef OP_CAS_FROM_ANY_WAIT
#undef OP_ANY
#undef OP_TOKEN
#undef END_ATOMIC_MACHINE
}
