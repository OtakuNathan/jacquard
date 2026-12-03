// Shared infrastructure for Jacquard single-word atomic concurrent state machines.
// Header-only C++14, exception-free by design, zero external dependencies.

#ifndef JACQUARD_ATOMIC_CORE_HPP
#define JACQUARD_ATOMIC_CORE_HPP

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

#include "jacquard/core.hpp"

namespace jacquard {

enum class AtomicPayloadKind : unsigned {
  None = 0,
  Epoch = 1,
  Counter = 2,
  Fields = 3,
};

enum class AtomicFieldPolicy : unsigned { Checked, Wrapping };
enum class AtomicFieldGuard : unsigned { Any, Zero, NonZero };

enum class AtomicOpKind : unsigned {
  Cas = 0,
  CasWait = 1,
  Any = 2,
  Token = 3,
  CasWhenZero = 4,
  CasWhenNonZero = 5,
  DecTo = 6,
  CasFromAny = 7,
  CasFromAnyWait = 8,
};

enum class AtomicPayloadOp : unsigned {
  Keep = 0,
  Inc = 1,
  Dec = 2,
};

template <class MachineTag, class Word>
struct AtomicToken {
  static_assert(std::is_unsigned<Word>::value,
                "AtomicToken Word must be an unsigned integral type");

  constexpr AtomicToken() noexcept : raw_(0) {}

  static constexpr AtomicToken from_raw(Word w) noexcept {
    return AtomicToken(w);
  }

  constexpr Word raw() const noexcept { return raw_; }

  constexpr bool operator==(const AtomicToken& rhs) const noexcept {
    return raw_ == rhs.raw_;
  }
  constexpr bool operator!=(const AtomicToken& rhs) const noexcept {
    return raw_ != rhs.raw_;
  }

 private:
  explicit constexpr AtomicToken(Word w) noexcept : raw_(w) {}
  Word raw_;
};

template <class State, class Word, class Token>
struct AtomicResult {
  bool committed;
  State observed;
  Word payload;
  Token token;

  explicit constexpr operator bool() const noexcept { return committed; }
};

namespace atomic_detail {

constexpr unsigned bit_width(std::size_t count) noexcept {
  unsigned bits = 1;
  std::size_t cap = 2;
  while (cap < count) {
    cap <<= 1u;
    ++bits;
  }
  return bits;
}

template <class Word>
constexpr Word low_bits_mask(unsigned bits) noexcept {
  return (bits >= std::numeric_limits<Word>::digits)
             ? static_cast<Word>(~Word(0))
             : static_cast<Word>((Word(1) << bits) - Word(1));
}

template <class Word>
constexpr bool is_always_lock_free() noexcept {
  return (std::is_same<Word, unsigned char>::value ? ATOMIC_CHAR_LOCK_FREE
          : std::is_same<Word, unsigned short>::value ? ATOMIC_SHORT_LOCK_FREE
          : std::is_same<Word, unsigned int>::value ? ATOMIC_INT_LOCK_FREE
          : std::is_same<Word, unsigned long>::value ? ATOMIC_LONG_LOCK_FREE
          : std::is_same<Word, unsigned long long>::value ? ATOMIC_LLONG_LOCK_FREE
                                                          : 0) == 2;
}

inline void spin_pause() noexcept {
  std::atomic_signal_fence(std::memory_order_seq_cst);
}

inline const char* payload_kind_name(AtomicPayloadKind k) noexcept {
  switch (k) {
    case AtomicPayloadKind::None:
      return "None";
    case AtomicPayloadKind::Epoch:
      return "Epoch";
    case AtomicPayloadKind::Counter:
      return "Counter";
    case AtomicPayloadKind::Fields:
      return "Fields";
  }
  return "None";
}

inline const char* op_kind_name(AtomicOpKind k) noexcept {
  switch (k) {
    case AtomicOpKind::Cas:
      return "Cas";
    case AtomicOpKind::CasWait:
      return "CasWait";
    case AtomicOpKind::Any:
      return "Any";
    case AtomicOpKind::Token:
      return "Token";
    case AtomicOpKind::CasWhenZero:
      return "CasWhenZero";
    case AtomicOpKind::CasWhenNonZero:
      return "CasWhenNonZero";
    case AtomicOpKind::DecTo:
      return "DecTo";
    case AtomicOpKind::CasFromAny:
      return "CasFromAny";
    case AtomicOpKind::CasFromAnyWait:
      return "CasFromAnyWait";
  }
  return "Cas";
}

inline const char* payload_op_name(AtomicPayloadOp p) noexcept {
  switch (p) {
    case AtomicPayloadOp::Keep:
      return "Keep";
    case AtomicPayloadOp::Inc:
      return "Inc";
    case AtomicPayloadOp::Dec:
      return "Dec";
  }
  return "Keep";
}

}  // namespace atomic_detail
}  // namespace jacquard

#endif  // JACQUARD_ATOMIC_CORE_HPP
