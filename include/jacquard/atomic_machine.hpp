// Jacquard Atomic: single-word lock-free concurrent state machine generator
// (header-only C++14, exception-free by design, zero external dependencies).
//
// There is intentionally no include guard. Redefine SM_DEF and include this file
// again to create a separate definition and public <Name> alias in namespace jacquard.
//
// DSL macros (used inside SM_DEF):
//   BEGIN_ATOMIC_MACHINE(Name, WordType)
//     STATE(S)
//     EPOCH(field_name)       // optional, mutually exclusive with COUNTER
//     COUNTER(field_name)     // optional, mutually exclusive with EPOCH
//     INIT(S)
//     INIT_PAYLOAD(N)         // optional initial payload (default 0; requires EPOCH/COUNTER)
//     TERMINAL(S)             // optional, repeatable
//     EXCLUSIVE(S)            // optional, repeatable (exclusive critical-section lock states)
//     OP_CAS(OpName, From, To, PayloadOp)
//     OP_CAS_WAIT(OpName, From, To, PayloadOp, WaitState)
//     OP_CAS_WHEN_ZERO(OpName, From, To, PayloadOp)
//     OP_CAS_WHEN_NONZERO(OpName, From, To, PayloadOp)
//     OP_DEC_TO(OpName, From, OnZeroState)
//     OP_CAS_FROM_ANY(OpName, To, PayloadOp)
//     OP_CAS_FROM_ANY_WAIT(OpName, To, PayloadOp)
//     OP_ANY(OpName, PayloadOp)
//     OP_TOKEN(OpName, From, To, PayloadOp)
//   END_ATOMIC_MACHINE
//
// PayloadOp is one of: KEEP, INC, DEC.
// Alternatively declare FIELD(Name, Bits, Checked|Wrapping) instead of
// EPOCH/COUNTER. In declaration order, fields occupy consecutive bits above
// the state; payload() and INIT_PAYLOAD address the first field. Use only:
//   OP_FIELDS(Name, From, To, Rules...)
//   OP_FIELDS_WAIT(Name, From, To, WaitState, Rules...)
//   OP_FIELDS_TOKEN(Name, From, To, Rules...)
// Each FIELD_RULE(Field, Any|Zero|NonZero, Keep|Inc|Dec) reads the original
// word. Unmentioned fields are kept; a field may appear at most once per op.

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "jacquard/atomic_core.hpp"

#ifndef SM_DEF
#error "SM_DEF must be defined before including jacquard/atomic_machine.hpp"
#endif

#define JACQUARD_PAYLOAD_OP_KEEP ::jacquard::AtomicPayloadOp::Keep
#define JACQUARD_PAYLOAD_OP_INC ::jacquard::AtomicPayloadOp::Inc
#define JACQUARD_PAYLOAD_OP_DEC ::jacquard::AtomicPayloadOp::Dec

namespace jacquard {

// Pass 1: open template definition, Word/Token types, and enum class State.
#define BEGIN_ATOMIC_MACHINE(Name, WordType)                                   \
  template <class DefinitionTag = void>                                        \
  struct JACQUARD_JOIN(Name, _atomic_definition) {                             \
    using Self = JACQUARD_JOIN(Name, _atomic_definition);                      \
    using Word = WordType;                                                     \
    using Token = ::jacquard::AtomicToken<Self, Word>;                         \
    static_assert(std::is_unsigned<Word>::value,                               \
                  "Atomic machine WordType must be an unsigned integral type");\
    static constexpr const char* name() noexcept { return JACQUARD_STR(Name); }\
    enum class State : std::size_t {
#define FIELD(F, Bits, Policy)
#define OP_FIELDS(OpName, F, T, ...)
#define OP_FIELDS_WAIT(OpName, F, T, W, ...)
#define OP_FIELDS_TOKEN(OpName, F, T, ...)
#define STATE(S) S,
#define EPOCH(F)
#define COUNTER(F)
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
#define END_ATOMIC_MACHINE \
  COUNT                    \
  }                        \
  ;
#include SM_DEF
#undef BEGIN_ATOMIC_MACHINE
#undef STATE
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef EPOCH
#undef COUNTER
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

// Pass 2: enum class Op.
#define BEGIN_ATOMIC_MACHINE(Name, WordType) enum class Op : std::size_t {
#define FIELD(F, Bits, Policy)
#define OP_FIELDS(OpName, F, T, ...) OpName,
#define OP_FIELDS_WAIT(OpName, F, T, W, ...) OpName,
#define OP_FIELDS_TOKEN(OpName, F, T, ...) OpName,
#define STATE(S)
#define EPOCH(F)
#define COUNTER(F)
#define INIT(S)
#define INIT_PAYLOAD(N)
#define TERMINAL(S)
#define EXCLUSIVE(S)
#define OP_CAS(OpName, F, T, P) OpName,
#define OP_CAS_WAIT(OpName, F, T, P, W) OpName,
#define OP_CAS_WHEN_ZERO(OpName, F, T, P) OpName,
#define OP_CAS_WHEN_NONZERO(OpName, F, T, P) OpName,
#define OP_DEC_TO(OpName, F, Z) OpName,
#define OP_CAS_FROM_ANY(OpName, T, P) OpName,
#define OP_CAS_FROM_ANY_WAIT(OpName, T, P) OpName,
#define OP_ANY(OpName, P) OpName,
#define OP_TOKEN(OpName, F, T, P) OpName,
#define END_ATOMIC_MACHINE \
  COUNT                    \
  }                        \
  ;
#include SM_DEF
#undef BEGIN_ATOMIC_MACHINE
#undef STATE
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef EPOCH
#undef COUNTER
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

  using Result = ::jacquard::AtomicResult<State, Word, Token>;

  static constexpr std::size_t NS = static_cast<std::size_t>(State::COUNT);
  static constexpr std::size_t NO = static_cast<std::size_t>(Op::COUNT);

  static_assert(NS >= 2, "Atomic machine must declare at least 2 states");
  static_assert(NO >= 1, "Atomic machine must declare at least 1 operation");

  static constexpr std::size_t ix(State s) noexcept {
    return static_cast<std::size_t>(s);
  }
  static constexpr std::size_t ix(Op o) noexcept {
    return static_cast<std::size_t>(o);
  }

// Pass 3: initial state.
#define BEGIN_ATOMIC_MACHINE(Name, WordType)
#define FIELD(F, Bits, Policy)
#define OP_FIELDS(OpName, F, T, ...)
#define OP_FIELDS_WAIT(OpName, F, T, W, ...)
#define OP_FIELDS_TOKEN(OpName, F, T, ...)
#define STATE(S)
#define EPOCH(F)
#define COUNTER(F)
#define INIT(S) static constexpr State kInitial = State::S;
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
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef EPOCH
#undef COUNTER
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

  static_assert(ix(kInitial) < NS, "INIT must name a declared state");

// Pass 4: optional EPOCH/COUNTER, INIT_PAYLOAD, TERMINAL, and EXCLUSIVE tables.
  template <class TableTag = void>
  struct MetaTables {
    static constexpr ::jacquard::AtomicPayloadKind kPayloadKinds[] = {
        ::jacquard::AtomicPayloadKind::None,
#define BEGIN_ATOMIC_MACHINE(Name, WordType)
#define FIELD(F, Bits, Policy)
#define OP_FIELDS(OpName, F, T, ...)
#define OP_FIELDS_WAIT(OpName, F, T, W, ...)
#define OP_FIELDS_TOKEN(OpName, F, T, ...)
#define STATE(S)
#define EPOCH(F) ::jacquard::AtomicPayloadKind::Epoch,
#define COUNTER(F) ::jacquard::AtomicPayloadKind::Counter,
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
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef EPOCH
#undef COUNTER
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
    };
    static constexpr std::size_t kPayloadKindsCount =
        sizeof(kPayloadKinds) / sizeof(kPayloadKinds[0]);

    static constexpr Word kInitPayloads[] = {
        Word(0),
#define BEGIN_ATOMIC_MACHINE(Name, WordType)
#define FIELD(F, Bits, Policy)
#define OP_FIELDS(OpName, F, T, ...)
#define OP_FIELDS_WAIT(OpName, F, T, W, ...)
#define OP_FIELDS_TOKEN(OpName, F, T, ...)
#define STATE(S)
#define EPOCH(F)
#define COUNTER(F)
#define INIT(S)
#define INIT_PAYLOAD(N) static_cast<Word>(N),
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
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef EPOCH
#undef COUNTER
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
    };
    static constexpr std::size_t kInitPayloadsCount =
        sizeof(kInitPayloads) / sizeof(kInitPayloads[0]);

    static constexpr State kTerminalStates[] = {
#define BEGIN_ATOMIC_MACHINE(Name, WordType)
#define FIELD(F, Bits, Policy)
#define OP_FIELDS(OpName, F, T, ...)
#define OP_FIELDS_WAIT(OpName, F, T, W, ...)
#define OP_FIELDS_TOKEN(OpName, F, T, ...)
#define STATE(S)
#define EPOCH(F)
#define COUNTER(F)
#define INIT(S)
#define INIT_PAYLOAD(N)
#define TERMINAL(S) State::S,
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
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef EPOCH
#undef COUNTER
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
        State::COUNT};
    static constexpr std::size_t kTerminalCount =
        (sizeof(kTerminalStates) / sizeof(kTerminalStates[0])) - 1;

    static constexpr State kExclusiveStates[] = {
#define BEGIN_ATOMIC_MACHINE(Name, WordType)
#define FIELD(F, Bits, Policy)
#define OP_FIELDS(OpName, F, T, ...)
#define OP_FIELDS_WAIT(OpName, F, T, W, ...)
#define OP_FIELDS_TOKEN(OpName, F, T, ...)
#define STATE(S)
#define EPOCH(F)
#define COUNTER(F)
#define INIT(S)
#define INIT_PAYLOAD(N)
#define TERMINAL(S)
#define EXCLUSIVE(S) State::S,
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
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef EPOCH
#undef COUNTER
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
        State::COUNT};
    static constexpr std::size_t kExclusiveCount =
        (sizeof(kExclusiveStates) / sizeof(kExclusiveStates[0])) - 1;
  };

  static constexpr unsigned kStateBits =
      ::jacquard::atomic_detail::bit_width(NS);
  static constexpr unsigned kWordBits = std::numeric_limits<Word>::digits;

  enum class Field : std::size_t {
#define BEGIN_ATOMIC_MACHINE(Name, WordType)
#define FIELD(F, Bits, Policy) F,
#define OP_FIELDS(OpName, F, T, ...)
#define OP_FIELDS_WAIT(OpName, F, T, W, ...)
#define OP_FIELDS_TOKEN(OpName, F, T, ...)
#define STATE(S)
#define EPOCH(F)
#define COUNTER(F)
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
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef EPOCH
#undef COUNTER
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
    COUNT
  };

  struct FieldDesc {
    const char* name;
    unsigned bits;
    ::jacquard::AtomicFieldPolicy policy;
  };

  static constexpr FieldDesc field_desc(Field field) noexcept {
    switch (field) {
#define BEGIN_ATOMIC_MACHINE(Name, WordType)
#define FIELD(F, Bits, Policy)                                                \
  case Field::F: return {#F, Bits, ::jacquard::AtomicFieldPolicy::Policy};
#define OP_FIELDS(OpName, F, T, ...)
#define OP_FIELDS_WAIT(OpName, F, T, W, ...)
#define OP_FIELDS_TOKEN(OpName, F, T, ...)
#define STATE(S)
#define EPOCH(F)
#define COUNTER(F)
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
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef EPOCH
#undef COUNTER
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
      default: return {nullptr, 0, ::jacquard::AtomicFieldPolicy::Checked};
    }
  }

  static constexpr std::size_t kNumFields = static_cast<std::size_t>(Field::COUNT);

  static constexpr bool fields_fit() noexcept {
    if (kStateBits > kWordBits) return false;
    unsigned remaining = kWordBits - kStateBits;
    for (std::size_t i = 0; i < kNumFields; ++i) {
      const auto bits = field_desc(static_cast<Field>(i)).bits;
      if (bits == 0 || bits > remaining) return false;
      remaining -= bits;
    }
    return true;
  }

  static_assert(fields_fit(), "FIELD widths must be positive and fit with the state in WordType");

  static constexpr unsigned field_shift(Field field) noexcept {
    unsigned shift = kStateBits;
    for (std::size_t i = 0; i < static_cast<std::size_t>(field); ++i) {
      shift += field_desc(static_cast<Field>(i)).bits;
    }
    return shift;
  }

  static constexpr Word field_mask(Field field) noexcept {
    return ::jacquard::atomic_detail::low_bits_mask<Word>(field_desc(field).bits);
  }

  static constexpr Word unpack_field(Word raw, Field field) noexcept {
    return static_cast<std::size_t>(field) < kNumFields
               ? static_cast<Word>((raw >> field_shift(field)) & field_mask(field))
               : Word(0);
  }

  static_assert(MetaTables<>::kPayloadKindsCount <= 2,
                "At most one EPOCH or COUNTER may be declared");
  static_assert(MetaTables<>::kInitPayloadsCount <= 2,
                "At most one INIT_PAYLOAD may be declared");

  static_assert(kNumFields == 0 || MetaTables<>::kPayloadKindsCount == 1,
                "FIELD cannot be combined with EPOCH or COUNTER");
  static constexpr ::jacquard::AtomicPayloadKind kPayloadKind =
      kNumFields != 0 ? ::jacquard::AtomicPayloadKind::Fields
                      : MetaTables<>::kPayloadKinds[MetaTables<>::kPayloadKindsCount - 1];
  static constexpr Word kInitialPayload =
      MetaTables<>::kInitPayloads[MetaTables<>::kInitPayloadsCount - 1];

  static_assert(
      kPayloadKind == ::jacquard::AtomicPayloadKind::None
          ? (kStateBits <= kWordBits)
          : (kStateBits < kWordBits),
      "WordType is too narrow for declared states and payload field");

  static constexpr unsigned kPayloadBits =
      kNumFields != 0 ? field_desc(static_cast<Field>(0)).bits : kWordBits - kStateBits;
  static_assert(
      kPayloadKind != ::jacquard::AtomicPayloadKind::Epoch ||
          kPayloadBits >= 30u,
      "EPOCH requires at least 30 payload bits to prevent practical "
      "wrap-around ABA (use a wider WordType such as uint64_t/size_t)");

  static constexpr Word kStateMask =
      ::jacquard::atomic_detail::low_bits_mask<Word>(kStateBits);
  static constexpr Word kPayloadMask =
      (kPayloadBits == 0u)
          ? Word(0)
          : ::jacquard::atomic_detail::low_bits_mask<Word>(kPayloadBits);
  static constexpr Word kPayloadUnit =
      (kPayloadBits == 0u) ? Word(0) : static_cast<Word>(Word(1) << kStateBits);

  static_assert(
      kPayloadKind != ::jacquard::AtomicPayloadKind::None ||
          MetaTables<>::kInitPayloadsCount == 1,
      "INIT_PAYLOAD requires an EPOCH, COUNTER, or FIELD declaration");
  static_assert(kInitialPayload <= kPayloadMask,
                "INIT_PAYLOAD exceeds available payload bit width");

  static constexpr Word pack(State s, Word payload) noexcept {
    return (kPayloadBits == 0u)
               ? static_cast<Word>(ix(s))
               : static_cast<Word>((static_cast<Word>(payload & kPayloadMask)
                                    << kStateBits) |
                                   static_cast<Word>(ix(s)));
  }

  static constexpr State unpack_state(Word raw) noexcept {
    return static_cast<State>(raw & kStateMask);
  }

  static constexpr Word unpack_payload(Word raw) noexcept {
    return (kPayloadBits == 0u) ? Word(0)
                                : static_cast<Word>((raw >> kStateBits) & kPayloadMask);
  }

  static constexpr bool is_terminal(State s) noexcept {
    for (std::size_t i = 0; i < MetaTables<>::kTerminalCount; ++i) {
      if (MetaTables<>::kTerminalStates[i] == s) return true;
    }
    return false;
  }

  static constexpr bool is_exclusive(State s) noexcept {
    for (std::size_t i = 0; i < MetaTables<>::kExclusiveCount; ++i) {
      if (MetaTables<>::kExclusiveStates[i] == s) return true;
    }
    return false;
  }

  static constexpr bool has_terminals() noexcept {
    return MetaTables<>::kTerminalCount > 0;
  }

  static constexpr bool has_exclusives() noexcept {
    return MetaTables<>::kExclusiveCount > 0;
  }

  static constexpr bool validate_state_sets() noexcept {
    for (std::size_t i = 0; i < MetaTables<>::kTerminalCount; ++i) {
      const State t = MetaTables<>::kTerminalStates[i];
      if (ix(t) >= NS) return false;
      if (is_exclusive(t)) return false;
    }
    for (std::size_t i = 0; i < MetaTables<>::kExclusiveCount; ++i) {
      const State e = MetaTables<>::kExclusiveStates[i];
      if (ix(e) >= NS) return false;
    }
    if (is_terminal(kInitial)) return false;
    if (is_exclusive(kInitial)) return false;
    return true;
  }

  static_assert(validate_state_sets(),
                "Invalid TERMINAL/EXCLUSIVE declaration: states must be valid, "
                "disjoint, and distinct from INIT");

  static const char* payload_name() noexcept {
    if (kNumFields != 0) return field_desc(static_cast<Field>(0)).name;
    static const char* const kNames[] = {
        "none",
#define BEGIN_ATOMIC_MACHINE(Name, WordType)
#define FIELD(F, Bits, Policy)
#define OP_FIELDS(OpName, F, T, ...)
#define OP_FIELDS_WAIT(OpName, F, T, W, ...)
#define OP_FIELDS_TOKEN(OpName, F, T, ...)
#define STATE(S)
#define EPOCH(F) #F,
#define COUNTER(F) #F,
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
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef EPOCH
#undef COUNTER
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
    };
    return kNames[(sizeof(kNames) / sizeof(kNames[0])) - 1];
  }

  static const char* state_name(State s) noexcept {
    static const char* const kNames[] = {
#define BEGIN_ATOMIC_MACHINE(Name, WordType)
#define FIELD(F, Bits, Policy)
#define OP_FIELDS(OpName, F, T, ...)
#define OP_FIELDS_WAIT(OpName, F, T, W, ...)
#define OP_FIELDS_TOKEN(OpName, F, T, ...)
#define STATE(S) #S,
#define EPOCH(F)
#define COUNTER(F)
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
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef EPOCH
#undef COUNTER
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
    };
    const std::size_t i = ix(s);
    return i < NS ? kNames[i] : "<invalid>";
  }

  static const char* op_name(Op o) noexcept {
    static const char* const kNames[] = {
#define BEGIN_ATOMIC_MACHINE(Name, WordType)
#define FIELD(F, Bits, Policy)
#define OP_FIELDS(OpName, F, T, ...) #OpName,
#define OP_FIELDS_WAIT(OpName, F, T, W, ...) #OpName,
#define OP_FIELDS_TOKEN(OpName, F, T, ...) #OpName,
#define STATE(S)
#define EPOCH(F)
#define COUNTER(F)
#define INIT(S)
#define INIT_PAYLOAD(N)
#define TERMINAL(S)
#define EXCLUSIVE(S)
#define OP_CAS(OpName, F, T, P) #OpName,
#define OP_CAS_WAIT(OpName, F, T, P, W) #OpName,
#define OP_CAS_WHEN_ZERO(OpName, F, T, P) #OpName,
#define OP_CAS_WHEN_NONZERO(OpName, F, T, P) #OpName,
#define OP_DEC_TO(OpName, F, Z) #OpName,
#define OP_CAS_FROM_ANY(OpName, T, P) #OpName,
#define OP_CAS_FROM_ANY_WAIT(OpName, T, P) #OpName,
#define OP_ANY(OpName, P) #OpName,
#define OP_TOKEN(OpName, F, T, P) #OpName,
#define END_ATOMIC_MACHINE
#include SM_DEF
#undef BEGIN_ATOMIC_MACHINE
#undef STATE
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef EPOCH
#undef COUNTER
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
    };
    const std::size_t i = ix(o);
    return i < NO ? kNames[i] : "<invalid>";
  }

  struct FieldRule {
    Field field = Field::COUNT;
    ::jacquard::AtomicFieldGuard guard = ::jacquard::AtomicFieldGuard::Any;
    ::jacquard::AtomicPayloadOp update = ::jacquard::AtomicPayloadOp::Keep;
  };

  template <Field F>
  static constexpr FieldRule field_rule(::jacquard::AtomicFieldGuard guard,
                                        ::jacquard::AtomicPayloadOp update) noexcept {
    static_assert(F != Field::COUNT, "FIELD_RULE must name a declared FIELD");
    return {F, guard, update};
  }

  struct OpDesc {
    Op op;
    ::jacquard::AtomicOpKind kind;
    State from;
    State to;
    ::jacquard::AtomicPayloadOp payload_op;
    State wait_state;
    FieldRule rules[kNumFields + 1] = {};
  };

  template <class TableTag = void>
  struct OpTables {
    static constexpr OpDesc kOps[] = {
#define BEGIN_ATOMIC_MACHINE(Name, WordType)
#define FIELD(F, Bits, Policy)
#define OP_FIELDS(OpName, F, T, ...)                                          \
  OpDesc{Op::OpName, ::jacquard::AtomicOpKind::Cas, State::F, State::T,         \
         ::jacquard::AtomicPayloadOp::Keep, State::COUNT, {__VA_ARGS__}},
#define OP_FIELDS_WAIT(OpName, F, T, W, ...)                                  \
  OpDesc{Op::OpName, ::jacquard::AtomicOpKind::CasWait, State::F, State::T,     \
         ::jacquard::AtomicPayloadOp::Keep, State::W, {__VA_ARGS__}},
#define OP_FIELDS_TOKEN(OpName, F, T, ...)                                    \
  OpDesc{Op::OpName, ::jacquard::AtomicOpKind::Token, State::F, State::T,       \
         ::jacquard::AtomicPayloadOp::Keep, State::COUNT, {__VA_ARGS__}},
#define FIELD_RULE(F, Guard, Update)                                           \
  field_rule<Field::F>(::jacquard::AtomicFieldGuard::Guard,                    \
                       ::jacquard::AtomicPayloadOp::Update)
#define STATE(S)
#define EPOCH(F)
#define COUNTER(F)
#define INIT(S)
#define INIT_PAYLOAD(N)
#define TERMINAL(S)
#define EXCLUSIVE(S)
#define OP_CAS(OpName, F, T, P)                                               \
  OpDesc{Op::OpName, ::jacquard::AtomicOpKind::Cas, State::F, State::T,       \
         JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P), State::COUNT},
#define OP_CAS_WAIT(OpName, F, T, P, W)                                       \
  OpDesc{Op::OpName, ::jacquard::AtomicOpKind::CasWait, State::F, State::T,   \
         JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P), State::W},
#define OP_CAS_WHEN_ZERO(OpName, F, T, P)                                     \
  OpDesc{Op::OpName, ::jacquard::AtomicOpKind::CasWhenZero, State::F,         \
         State::T, JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P), State::COUNT},
#define OP_CAS_WHEN_NONZERO(OpName, F, T, P)                                  \
  OpDesc{Op::OpName, ::jacquard::AtomicOpKind::CasWhenNonZero, State::F,      \
         State::T, JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P), State::COUNT},
#define OP_DEC_TO(OpName, F, Z)                                               \
  OpDesc{Op::OpName, ::jacquard::AtomicOpKind::DecTo, State::F, State::Z,     \
         ::jacquard::AtomicPayloadOp::Dec, State::COUNT},
#define OP_CAS_FROM_ANY(OpName, T, P)                                         \
  OpDesc{Op::OpName, ::jacquard::AtomicOpKind::CasFromAny, State::COUNT,      \
         State::T, JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P), State::COUNT},
#define OP_CAS_FROM_ANY_WAIT(OpName, T, P)                                    \
  OpDesc{Op::OpName, ::jacquard::AtomicOpKind::CasFromAnyWait, State::COUNT,  \
         State::T, JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P), State::COUNT},
#define OP_ANY(OpName, P)                                                     \
  OpDesc{Op::OpName, ::jacquard::AtomicOpKind::Any, State::COUNT,             \
         State::COUNT, JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P), State::COUNT},
#define OP_TOKEN(OpName, F, T, P)                                             \
  OpDesc{Op::OpName, ::jacquard::AtomicOpKind::Token, State::F, State::T,     \
         JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P), State::COUNT},
#define END_ATOMIC_MACHINE
#include SM_DEF
#undef BEGIN_ATOMIC_MACHINE
#undef STATE
#undef FIELD_RULE
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef EPOCH
#undef COUNTER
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
    };
    static constexpr std::size_t kOpsCount = sizeof(kOps) / sizeof(kOps[0]);
  };

  static constexpr std::size_t kNumOps = OpTables<>::kOpsCount;
  static constexpr const OpDesc* ops() noexcept { return OpTables<>::kOps; }

  static constexpr bool payload_op_allowed(::jacquard::AtomicPayloadOp p) noexcept {
    return (kPayloadKind == ::jacquard::AtomicPayloadKind::None)
               ? (p == ::jacquard::AtomicPayloadOp::Keep)
               : (kPayloadKind == ::jacquard::AtomicPayloadKind::Epoch)
                     ? (p != ::jacquard::AtomicPayloadOp::Dec)
                     : true;
  }

  static constexpr bool valid_field_rules(const OpDesc& d) noexcept {
    if ((kNumFields == 0) != (d.rules[0].field == Field::COUNT)) return false;
    for (std::size_t i = 0; d.rules[i].field != Field::COUNT; ++i) {
      if (i == kNumFields) return false;
      for (std::size_t j = 0; j < i; ++j) {
        if (d.rules[i].field == d.rules[j].field) return false;
      }
    }
    return true;
  }

  static constexpr bool validate_ops() noexcept {
    for (std::size_t i = 0; i < kNumOps; ++i) {
      const OpDesc& d = OpTables<>::kOps[i];
      if (!valid_field_rules(d)) return false;
      if (!payload_op_allowed(d.payload_op)) return false;
      if (d.kind == ::jacquard::AtomicOpKind::Any) {
        if (d.payload_op == ::jacquard::AtomicPayloadOp::Keep) return false;
        continue;
      }
      if (d.kind == ::jacquard::AtomicOpKind::CasFromAny ||
          d.kind == ::jacquard::AtomicOpKind::CasFromAnyWait) {
        if (ix(d.to) >= NS) return false;
        if (d.kind == ::jacquard::AtomicOpKind::CasFromAnyWait &&
            !has_exclusives()) {
          return false;
        }
        continue;
      }
      if (ix(d.from) >= NS || ix(d.to) >= NS) return false;
      if (is_terminal(d.from) && d.from != d.to) return false;
      if (d.kind == ::jacquard::AtomicOpKind::CasWait) {
        if (ix(d.wait_state) >= NS) return false;
        if (d.wait_state == d.from) return false;
        if (is_terminal(d.wait_state)) return false;
      }
      if (d.kind == ::jacquard::AtomicOpKind::CasWhenZero) {
        if (kPayloadKind != ::jacquard::AtomicPayloadKind::Counter) return false;
        if (d.payload_op == ::jacquard::AtomicPayloadOp::Dec) return false;
      }
      if (d.kind == ::jacquard::AtomicOpKind::CasWhenNonZero) {
        if (kPayloadKind != ::jacquard::AtomicPayloadKind::Counter) return false;
      }
      if (d.kind == ::jacquard::AtomicOpKind::DecTo) {
        if (kPayloadKind != ::jacquard::AtomicPayloadKind::Counter) return false;
        if (is_exclusive(d.to)) return false;
      }
      if (d.kind == ::jacquard::AtomicOpKind::Token) {
        if (has_exclusives() && !is_exclusive(d.from)) return false;
      }
    }
    return true;
  }

  static_assert(validate_ops(),
                "Invalid atomic operation: check state bounds, terminal "
                "irreversibility, wait-state liveness, payload op kind, and FIELD rules");

  static constexpr bool has_token_ops() noexcept {
    for (std::size_t i = 0; i < kNumOps; ++i) {
      if (OpTables<>::kOps[i].kind == ::jacquard::AtomicOpKind::Token) {
        return true;
      }
    }
    return false;
  }

  template <class Fn>
  static void for_each_terminal(Fn&& fn) {
    for (std::size_t i = 0; i < MetaTables<>::kTerminalCount; ++i) {
      fn(MetaTables<>::kTerminalStates[i]);
    }
  }

  template <class Fn>
  static void for_each_exclusive(Fn&& fn) {
    for (std::size_t i = 0; i < MetaTables<>::kExclusiveCount; ++i) {
      fn(MetaTables<>::kExclusiveStates[i]);
    }
  }

  class Machine {
   public:
    using Word = Self::Word;
    using State = Self::State;
    using Op = Self::Op;
    using Token = Self::Token;
    using Result = Self::Result;

    Machine() noexcept : word_(pack(kInitial, kInitialPayload)) {}

    template <
        ::jacquard::AtomicPayloadKind K = kPayloadKind,
        typename std::enable_if<K != ::jacquard::AtomicPayloadKind::None,
                                int>::type = 0>
    explicit Machine(Word initial_payload) noexcept
        : word_(pack(kInitial, initial_payload <= kPayloadMask
                                   ? initial_payload
                                   : kPayloadMask)) {}

    Machine(const Machine&) = delete;
    Machine& operator=(const Machine&) = delete;
    Machine(Machine&&) = delete;
    Machine& operator=(Machine&&) = delete;

    State state(std::memory_order order = std::memory_order_acquire) const
        noexcept {
      return unpack_state(word_.load(order));
    }

    Word payload(std::memory_order order = std::memory_order_acquire) const
        noexcept {
      return unpack_payload(word_.load(order));
    }

    Word raw(std::memory_order order = std::memory_order_acquire) const
        noexcept {
      return word_.load(order);
    }

    Token snapshot(std::memory_order order = std::memory_order_acquire) const
        noexcept {
      return Token::from_raw(word_.load(order));
    }

    bool is_terminal_now(
        std::memory_order order = std::memory_order_acquire) const noexcept {
      return is_terminal(state(order));
    }

// Pass 5: emit direct, inlineable, noexcept methods for each declared op.
#define BEGIN_ATOMIC_MACHINE(Name, WordType)
#define FIELD(F, Bits, Policy)
#define OP_FIELDS(OpName, F, T, ...)                                          \
  Result OpName() noexcept { return exec_fields<Op::OpName>(); }
#define OP_FIELDS_WAIT(OpName, F, T, W, ...) OP_FIELDS(OpName, F, T, __VA_ARGS__)
#define OP_FIELDS_TOKEN(OpName, F, T, ...)                                    \
  Result OpName(Token expected) noexcept {                                    \
    return exec_fields_token<Op::OpName>(expected);                            \
  }
#define STATE(S)
#define EPOCH(F)
#define COUNTER(F)
#define INIT(S)
#define INIT_PAYLOAD(N)
#define TERMINAL(S)
#define EXCLUSIVE(S)
#define OP_CAS(OpName, F, T, P)                                               \
  Result OpName() noexcept {                                                  \
    return exec_cas<State::F, State::T,                                       \
                    JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P), false,            \
                    State::COUNT, PayloadGuard::None>();                      \
  }
#define OP_CAS_WAIT(OpName, F, T, P, W)                                       \
  Result OpName() noexcept {                                                  \
    return exec_cas<State::F, State::T,                                       \
                    JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P), true, State::W,   \
                    PayloadGuard::None>();                                    \
  }
#define OP_CAS_WHEN_ZERO(OpName, F, T, P)                                     \
  Result OpName() noexcept {                                                  \
    return exec_cas<State::F, State::T,                                       \
                    JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P), false,            \
                    State::COUNT, PayloadGuard::Zero>();                      \
  }
#define OP_CAS_WHEN_NONZERO(OpName, F, T, P)                                  \
  Result OpName() noexcept {                                                  \
    return exec_cas<State::F, State::T,                                       \
                    JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P), false,            \
                    State::COUNT, PayloadGuard::NonZero>();                   \
  }
#define OP_DEC_TO(OpName, F, Z)                                               \
  Result OpName() noexcept { return exec_dec_to<State::F, State::Z>(); }
#define OP_CAS_FROM_ANY(OpName, T, P)                                         \
  Result OpName() noexcept {                                                  \
    return exec_from_any<State::T, JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P),    \
                         false>();                                            \
  }
#define OP_CAS_FROM_ANY_WAIT(OpName, T, P)                                    \
  Result OpName() noexcept {                                                  \
    return exec_from_any<State::T, JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P),    \
                         true>();                                             \
  }
#define OP_ANY(OpName, P)                                                     \
  Result OpName() noexcept {                                                  \
    return exec_any<JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P)>();                \
  }
#define OP_TOKEN(OpName, F, T, P)                                             \
  Result OpName(Token expected) noexcept {                                    \
    return exec_token<State::F, State::T,                                     \
                      JACQUARD_JOIN(JACQUARD_PAYLOAD_OP_, P)>(expected);      \
  }
#define END_ATOMIC_MACHINE
#include SM_DEF
#undef BEGIN_ATOMIC_MACHINE
#undef STATE
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef EPOCH
#undef COUNTER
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

   private:
    static Result field_result(bool committed, Word raw) noexcept {
      return {committed, unpack_state(raw), unpack_payload(raw), Token::from_raw(raw)};
    }

    static bool compute_fields(const OpDesc& d, Word cur, Word& desired) noexcept {
      desired = static_cast<Word>((cur & ~kStateMask) | static_cast<Word>(ix(d.to)));
      for (const auto& rule : d.rules) {
        if (rule.field == Field::COUNT) break;
        const Word value = unpack_field(cur, rule.field);
        using Guard = ::jacquard::AtomicFieldGuard;
        using Update = ::jacquard::AtomicPayloadOp;
        if ((rule.guard == Guard::Zero && value != 0) ||
            (rule.guard == Guard::NonZero && value == 0)) return false;
        if (rule.update == Update::Keep) continue;
        const Word mask = field_mask(rule.field);
        const bool inc = rule.update == Update::Inc;
        const bool at_limit = inc ? value == mask : value == 0;
        if (at_limit && field_desc(rule.field).policy ==
                            ::jacquard::AtomicFieldPolicy::Checked) return false;
        const Word next = at_limit ? (inc ? Word(0) : mask)
                                  : (inc ? static_cast<Word>(value + 1)
                                         : static_cast<Word>(value - 1));
        const unsigned shift = field_shift(rule.field);
        desired = static_cast<Word>((desired & ~(mask << shift)) | (next << shift));
      }
      return true;
    }

    template <Op O>
    Result exec_fields() noexcept {
      constexpr const auto& d = OpTables<>::kOps[ix(O)];
      Word cur = word_.load(std::memory_order_acquire);
      for (;;) {
        const State observed = unpack_state(cur);
        if (d.kind == ::jacquard::AtomicOpKind::CasWait && observed == d.wait_state) {
          ::jacquard::atomic_detail::spin_pause();
          cur = word_.load(std::memory_order_acquire);
          continue;
        }
        Word desired;
        if (observed != d.from || !compute_fields(d, cur, desired)) {
          return field_result(false, cur);
        }
        if (word_.compare_exchange_weak(cur, desired, std::memory_order_acq_rel,
                                        std::memory_order_acquire)) {
          return field_result(true, desired);
        }
        ::jacquard::atomic_detail::spin_pause();
      }
    }

    template <Op O>
    Result exec_fields_token(Token expected) noexcept {
      constexpr const auto& d = OpTables<>::kOps[ix(O)];
      Word cur = expected.raw();
      Word desired;
      if (unpack_state(cur) != d.from || !compute_fields(d, cur, desired)) {
        return field_result(false, word_.load(std::memory_order_acquire));
      }
      if (word_.compare_exchange_strong(cur, desired, std::memory_order_acq_rel,
                                        std::memory_order_acquire)) {
        return field_result(true, desired);
      }
      return field_result(false, cur);
    }

    enum class PayloadGuard : unsigned { None = 0, Zero = 1, NonZero = 2 };

    static bool check_payload_guard(Word p, PayloadGuard g) noexcept {
      if (g == PayloadGuard::Zero) return p == Word(0);
      if (g == PayloadGuard::NonZero) return p != Word(0);
      return true;
    }

    static bool compute_next_payload(Word cur, ::jacquard::AtomicPayloadOp op,
                                     Word& out) noexcept {
      if (op == ::jacquard::AtomicPayloadOp::Keep) {
        out = cur;
        return true;
      }
      if (op == ::jacquard::AtomicPayloadOp::Inc) {
        if (kPayloadKind == ::jacquard::AtomicPayloadKind::Counter) {
          if (cur >= kPayloadMask) return false;
          out = static_cast<Word>(cur + Word(1));
          return true;
        }
        out = static_cast<Word>((cur + Word(1)) & kPayloadMask);
        return true;
      }
      if (cur == Word(0)) return false;
      out = static_cast<Word>(cur - Word(1));
      return true;
    }

    template <State From, State To, ::jacquard::AtomicPayloadOp P, bool HasWait,
              State WaitState, PayloadGuard Guard>
    Result exec_cas() noexcept {
      Word cur = word_.load(std::memory_order_acquire);
      for (;;) {
        const State s = unpack_state(cur);
        const Word p = unpack_payload(cur);
        if (s == From) {
          if (!check_payload_guard(p, Guard)) {
            return Result{false, s, p, Token::from_raw(cur)};
          }
          Word next_p = p;
          if (!compute_next_payload(p, P, next_p)) {
            return Result{false, s, p, Token::from_raw(cur)};
          }
          const Word desired = pack(To, next_p);
          if (word_.compare_exchange_weak(cur, desired,
                                          std::memory_order_acq_rel,
                                          std::memory_order_acquire)) {
            return Result{true, To, next_p, Token::from_raw(desired)};
          }
          ::jacquard::atomic_detail::spin_pause();
          continue;
        }
        if (HasWait && s == WaitState) {
          ::jacquard::atomic_detail::spin_pause();
          cur = word_.load(std::memory_order_acquire);
          continue;
        }
        return Result{false, s, p, Token::from_raw(cur)};
      }
    }

    template <State From, State OnZeroState>
    Result exec_dec_to() noexcept {
      Word cur = word_.load(std::memory_order_acquire);
      for (;;) {
        const State s = unpack_state(cur);
        const Word p = unpack_payload(cur);
        if (s != From || p == Word(0)) {
          return Result{false, s, p, Token::from_raw(cur)};
        }
        const Word next_p = static_cast<Word>(p - Word(1));
        const State next_s = (next_p == Word(0)) ? OnZeroState : From;
        const Word desired = pack(next_s, next_p);
        if (word_.compare_exchange_weak(cur, desired,
                                        std::memory_order_acq_rel,
                                        std::memory_order_acquire)) {
          return Result{true, next_s, next_p, Token::from_raw(desired)};
        }
        ::jacquard::atomic_detail::spin_pause();
      }
    }

    template <State To, ::jacquard::AtomicPayloadOp P, bool WaitExclusive>
    Result exec_from_any() noexcept {
      Word cur = word_.load(std::memory_order_acquire);
      for (;;) {
        const State s = unpack_state(cur);
        const Word p = unpack_payload(cur);
        if (is_exclusive(s)) {
          if (WaitExclusive) {
            ::jacquard::atomic_detail::spin_pause();
            cur = word_.load(std::memory_order_acquire);
            continue;
          }
          return Result{false, s, p, Token::from_raw(cur)};
        }
        if (is_terminal(s) || s == To) {
          return Result{false, s, p, Token::from_raw(cur)};
        }
        Word next_p = p;
        if (!compute_next_payload(p, P, next_p)) {
          return Result{false, s, p, Token::from_raw(cur)};
        }
        const Word desired = pack(To, next_p);
        if (word_.compare_exchange_weak(cur, desired,
                                        std::memory_order_acq_rel,
                                        std::memory_order_acquire)) {
          return Result{true, To, next_p, Token::from_raw(desired)};
        }
        ::jacquard::atomic_detail::spin_pause();
      }
    }

    template <::jacquard::AtomicPayloadOp P>
    Result exec_any() noexcept {
      Word cur = word_.load(std::memory_order_acquire);
      for (;;) {
        const State s = unpack_state(cur);
        const Word p = unpack_payload(cur);
        Word next_p = p;
        if (!compute_next_payload(p, P, next_p)) {
          return Result{false, s, p, Token::from_raw(cur)};
        }
        const Word desired = pack(s, next_p);
        if (word_.compare_exchange_weak(cur, desired,
                                        std::memory_order_acq_rel,
                                        std::memory_order_acquire)) {
          return Result{true, s, next_p, Token::from_raw(desired)};
        }
        ::jacquard::atomic_detail::spin_pause();
      }
    }

    template <State From, State To, ::jacquard::AtomicPayloadOp P>
    Result exec_token(Token expected) noexcept {
      Word cur = expected.raw();
      if (unpack_state(cur) != From) {
        const Word actual = word_.load(std::memory_order_acquire);
        return Result{false, unpack_state(actual), unpack_payload(actual),
                      Token::from_raw(actual)};
      }
      const Word p = unpack_payload(cur);
      Word next_p = p;
      if (!compute_next_payload(p, P, next_p)) {
        return Result{false, unpack_state(cur), p, Token::from_raw(cur)};
      }
      const Word desired = pack(To, next_p);
      if (word_.compare_exchange_strong(cur, desired,
                                        std::memory_order_acq_rel,
                                        std::memory_order_acquire)) {
        return Result{true, To, next_p, Token::from_raw(desired)};
      }
      return Result{false, unpack_state(cur), unpack_payload(cur),
                    Token::from_raw(cur)};
    }

    std::atomic<Word> word_;
  };
};

// Pass 6: C++14 ODR-safe out-of-class definitions and public <Name> alias.
#define BEGIN_ATOMIC_MACHINE(Name, WordType)                                   \
  template <class DefinitionTag>                                               \
  constexpr std::size_t                                                        \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::NS;              \
  template <class DefinitionTag>                                               \
  constexpr std::size_t                                                        \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::NO;              \
  template <class DefinitionTag>                                               \
  constexpr std::size_t                                                        \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::kNumFields;       \
  template <class DefinitionTag>                                               \
  constexpr typename JACQUARD_JOIN(Name, _atomic_definition)<                  \
      DefinitionTag>::State                                                    \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::kInitial;        \
  template <class DefinitionTag>                                               \
  constexpr ::jacquard::AtomicPayloadKind                                      \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::kPayloadKind;    \
  template <class DefinitionTag>                                               \
  constexpr WordType                                                           \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::kInitialPayload; \
  template <class DefinitionTag>                                               \
  constexpr unsigned                                                           \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::kStateBits;      \
  template <class DefinitionTag>                                               \
  constexpr unsigned                                                           \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::kPayloadBits;    \
  template <class DefinitionTag>                                               \
  constexpr WordType                                                           \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::kStateMask;      \
  template <class DefinitionTag>                                               \
  constexpr WordType                                                           \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::kPayloadMask;    \
  template <class DefinitionTag>                                               \
  constexpr WordType                                                           \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::kPayloadUnit;    \
  template <class DefinitionTag>                                               \
  constexpr std::size_t                                                        \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::kNumOps;         \
  template <class DefinitionTag>                                               \
  template <class TableTag>                                                    \
  constexpr ::jacquard::AtomicPayloadKind                                      \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::MetaTables<      \
          TableTag>::kPayloadKinds[];                                          \
  template <class DefinitionTag>                                               \
  template <class TableTag>                                                    \
  constexpr WordType                                                           \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::MetaTables<      \
          TableTag>::kInitPayloads[];                                          \
  template <class DefinitionTag>                                               \
  template <class TableTag>                                                    \
  constexpr typename JACQUARD_JOIN(Name, _atomic_definition)<                  \
      DefinitionTag>::State                                                    \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::MetaTables<      \
          TableTag>::kTerminalStates[];                                        \
  template <class DefinitionTag>                                               \
  template <class TableTag>                                                    \
  constexpr typename JACQUARD_JOIN(Name, _atomic_definition)<                  \
      DefinitionTag>::State                                                    \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::MetaTables<      \
          TableTag>::kExclusiveStates[];                                       \
  template <class DefinitionTag>                                               \
  template <class TableTag>                                                    \
  constexpr typename JACQUARD_JOIN(Name, _atomic_definition)<                  \
      DefinitionTag>::OpDesc                                                   \
      JACQUARD_JOIN(Name, _atomic_definition)<DefinitionTag>::OpTables<        \
          TableTag>::kOps[];                                                   \
  using Name = JACQUARD_JOIN(Name, _atomic_definition)<>;
#define FIELD(F, Bits, Policy)
#define OP_FIELDS(OpName, F, T, ...)
#define OP_FIELDS_WAIT(OpName, F, T, W, ...)
#define OP_FIELDS_TOKEN(OpName, F, T, ...)
#define STATE(S)
#define EPOCH(F)
#define COUNTER(F)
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
#undef FIELD
#undef OP_FIELDS
#undef OP_FIELDS_WAIT
#undef OP_FIELDS_TOKEN
#undef EPOCH
#undef COUNTER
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

}  // namespace jacquard

#undef JACQUARD_PAYLOAD_OP_KEEP
#undef JACQUARD_PAYLOAD_OP_INC
#undef JACQUARD_PAYLOAD_OP_DEC

#ifndef JACQUARD_KEEP_MACROS
#undef SM_DEF
#endif
