#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

#define CHECK(expr)                                                          \
  do {                                                                       \
    if (!(expr)) {                                                           \
      std::fprintf(stderr, "CHECK failed at %s:%d: %s\n", __FILE__,          \
                   __LINE__, #expr);                                         \
      std::abort();                                                          \
    }                                                                        \
  } while (false)

#define SM_DEF "jacquard/flow_controller.inc"
#include "jacquard/atomic_machine.hpp"

#define SM_DEF "jacquard/close_gate.inc"
#include "jacquard/atomic_machine.hpp"

#define SM_DEF "jacquard/oneshot.inc"
#include "jacquard/atomic_machine.hpp"

#define SM_DEF "jacquard/ref_lease.inc"
#include "jacquard/atomic_machine.hpp"

#define SM_DEF "jacquard/awaitable.inc"
#include "jacquard/atomic_machine.hpp"

#define SM_DEF "jacquard/rwlock.inc"
#include "jacquard/atomic_machine.hpp"

#define SM_DEF "models/packed_fixture.inc"
#include "jacquard/atomic_machine.hpp"

namespace {

using FC = jacquard::FlowController;
using CG = jacquard::CloseGate;
using OS = jacquard::OneShot;
using RL = jacquard::RefLease;
using AW = jacquard::Awaitable;
using RW = jacquard::SpinRWLock;

// Verify exact bit-packing parity with flux_foundry::flow_controller and close_gate.
static_assert(FC::kStateBits == 2u, "FlowController uses 2 mode bits");
static_assert(FC::kStateMask == std::size_t(3), "FlowController mask is 3");
static_assert(FC::kPayloadUnit == std::size_t(4), "FlowController epoch unit is 4");
static_assert(FC::kPayloadKind == jacquard::AtomicPayloadKind::Epoch,
              "FlowController uses Epoch payload");
static_assert(FC::is_terminal(FC::State::Hard), "Hard is terminal");
static_assert(FC::is_terminal(FC::State::Soft), "Soft is terminal");
static_assert(FC::is_exclusive(FC::State::Locked), "Locked is exclusive");
static_assert(!FC::is_terminal(FC::State::None), "None is not terminal");

static_assert(CG::kStateBits == 1u, "CloseGate uses 1 mode bit");
static_assert(CG::kStateMask == std::size_t(1), "CloseGate mask is 1");
static_assert(CG::kPayloadUnit == std::size_t(2), "CloseGate counter unit is 2");
static_assert(CG::kPayloadKind == jacquard::AtomicPayloadKind::Counter,
              "CloseGate uses Counter payload");

static_assert(OS::kStateBits == 1u, "OneShot uses 1 mode bit");
static_assert(OS::kPayloadKind == jacquard::AtomicPayloadKind::None,
              "OneShot has no payload");

static_assert(RL::kInitialPayload == std::size_t(1),
              "RefLease starts with 1 reference");
static_assert(AW::kStateBits == 2u, "Awaitable uses 2 mode bits");
static_assert(RW::is_exclusive(RW::State::WriteLocked),
              "SpinRWLock WriteLocked is exclusive");

static_assert(noexcept(std::declval<FC::Machine&>().Lock()),
              "Generated atomic ops must be noexcept");
static_assert(noexcept(std::declval<FC::Machine&>().Unlock(FC::Token{})),
              "Generated token ops must be noexcept");
static_assert(noexcept(std::declval<CG::Machine&>().TryAcquire()),
              "Generated atomic ops must be noexcept");

void test_flow_controller_reentrant_aba() {
  FC::Machine ctrl;
  CHECK(ctrl.state() == FC::State::None);
  CHECK(ctrl.payload() == 0);

  // Outer step acquires lock at epoch 0.
  const auto outer = ctrl.Lock();
  CHECK(outer.committed);
  CHECK(outer.observed == FC::State::Locked);
  CHECK(outer.payload == 0);

  // Synchronous submit callback claims the held lock via ClaimLock(outer.token).
  const auto claimed = ctrl.ClaimLock(outer.token);
  CHECK(claimed.committed);
  CHECK(claimed.observed == FC::State::Locked);
  CHECK(claimed.payload == 1);

  // A duplicate ClaimLock with the old token must fail.
  const auto dup_claim = ctrl.ClaimLock(outer.token);
  CHECK(!dup_claim.committed);

  // Inner callback finishes and unlocks with its bumped token -> (None, 2).
  const auto inner_unlock = ctrl.Unlock(claimed.token);
  CHECK(inner_unlock.committed);
  CHECK(inner_unlock.observed == FC::State::None);
  CHECK(inner_unlock.payload == 2);

  // Next pipeline step acquires lock at epoch 2.
  const auto next_step = ctrl.Lock();
  CHECK(next_step.committed);
  CHECK(next_step.observed == FC::State::Locked);
  CHECK(next_step.payload == 2);

  // Outer guard unwinds and attempts Unlock(outer.token): MUST NOT touch next_step!
  const auto stale_unlock = ctrl.Unlock(outer.token);
  CHECK(!stale_unlock.committed);
  CHECK(ctrl.state() == FC::State::Locked);
  CHECK(ctrl.payload() == 2);

  // Genuine owner unlocks cleanly -> (None, 3).
  const auto next_unlock = ctrl.Unlock(next_step.token);
  CHECK(next_unlock.committed);
  CHECK(ctrl.state() == FC::State::None);
  CHECK(ctrl.payload() == 3);

  // Terminal cancel commits once; subsequent Lock / CancelSoft fail.
  const auto c1 = ctrl.CancelHard();
  CHECK(c1.committed);
  CHECK(c1.observed == FC::State::Hard);
  CHECK(ctrl.is_terminal_now());

  CHECK(!ctrl.CancelSoft().committed);
  CHECK(!ctrl.Lock().committed);
}

void test_flow_controller_concurrent_stress() {
  for (int iter = 0; iter < 500; ++iter) {
    FC::Machine ctrl;
    int non_atomic_handler = 0;
    std::atomic<int> cancel_wins{0};
    std::atomic<bool> saw_valid_handler{true};

    std::thread runner([&]() {
      for (int step = 0; step < 32; ++step) {
        const auto lk = ctrl.Lock();
        if (!lk.committed) {
          break;
        }
        non_atomic_handler = step + 1;
        if ((step & 1) == 0) {
          // Simulate synchronous reentrant resume + stale outer unlock.
          const auto claimed = ctrl.ClaimLock(lk.token);
          CHECK(claimed.committed);
          non_atomic_handler = 0;
          const auto unlk = ctrl.Unlock(claimed.token);
          CHECK(unlk.committed);
          const auto stale = ctrl.Unlock(lk.token);
          CHECK(!stale.committed);
        } else {
          const auto unlk = ctrl.Unlock(lk.token);
          CHECK(unlk.committed);
        }
      }
    });

    auto cancel_fn = [&](bool hard) {
      const auto r = hard ? ctrl.CancelHard() : ctrl.CancelSoft();
      if (r.committed) {
        cancel_wins.fetch_add(1, std::memory_order_relaxed);
        // Exclusive access to non_atomic_handler after winning terminal cancel.
        const int h = non_atomic_handler;
        if (h < 0 || h > 32) {
          saw_valid_handler.store(false, std::memory_order_relaxed);
        }
        non_atomic_handler = -1;
      }
    };

    std::thread c1(cancel_fn, true);
    std::thread c2(cancel_fn, false);
    runner.join();
    c1.join();
    c2.join();

    CHECK(cancel_wins.load() == 1);
    CHECK(saw_valid_handler.load());
    CHECK(ctrl.is_terminal_now());
  }
}

void test_close_gate_concurrent() {
  for (int iter = 0; iter < 300; ++iter) {
    CG::Machine gate;
    std::atomic<int> acquired_count{0};
    std::atomic<int> close_wins{0};
    std::atomic<int> drained_notifications{0};

    // Underflow check on fresh gate.
    CHECK(!gate.Release().committed);

    std::vector<std::thread> workers;
    for (int t = 0; t < 4; ++t) {
      workers.emplace_back([&]() {
        for (int i = 0; i < 64; ++i) {
          const auto acq = gate.TryAcquire();
          if (!acq.committed) {
            CHECK(acq.observed == CG::State::Closing);
            break;
          }
          acquired_count.fetch_add(1, std::memory_order_relaxed);
          const auto rel = gate.Release();
          CHECK(rel.committed);
          if (rel.observed == CG::State::Closing && rel.payload == 0) {
            drained_notifications.fetch_add(1, std::memory_order_relaxed);
          }
        }
      });
    }

    auto closer = [&]() {
      const auto cl = gate.CloseWithTicket();
      if (cl.committed) {
        close_wins.fetch_add(1, std::memory_order_relaxed);
        const auto rel = gate.Release();
        CHECK(rel.committed);
        if (rel.observed == CG::State::Closing && rel.payload == 0) {
          drained_notifications.fetch_add(1, std::memory_order_relaxed);
        }
      }
    };

    std::thread cl1(closer);
    std::thread cl2(closer);
    for (auto& w : workers) w.join();
    cl1.join();
    cl2.join();

    CHECK(close_wins.load() == 1);
    CHECK(gate.state() == CG::State::Closing);
    CHECK(gate.payload() == 0);
    CHECK(drained_notifications.load() == 1);
    CHECK(!gate.TryAcquire().committed);
    CHECK(!gate.Release().committed);
  }
}

void test_oneshot_concurrent() {
  for (int iter = 0; iter < 200; ++iter) {
    OS::Machine latch;
    std::atomic<int> wins{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 6; ++t) {
      threads.emplace_back([&]() {
        if (latch.Fire().committed) {
          wins.fetch_add(1, std::memory_order_relaxed);
        }
      });
    }
    for (auto& th : threads) th.join();
    CHECK(wins.load() == 1);
    CHECK(latch.state() == OS::State::Fired);
  }
}

void test_ref_lease_concurrent() {
  // Default INIT_PAYLOAD(1) + TryRetain / Release + runtime initial payload N.
  for (int iter = 0; iter < 300; ++iter) {
    RL::Machine lease;
    CHECK(lease.state() == RL::State::Alive);
    CHECK(lease.payload() == 1);

    std::atomic<int> destroy_wins{0};
    std::vector<std::thread> borrowers;
    for (int t = 0; t < 4; ++t) {
      borrowers.emplace_back([&]() {
        for (int i = 0; i < 32; ++i) {
          const auto r = lease.TryRetain();
          if (!r.committed) {
            CHECK(r.observed == RL::State::Dead);
            CHECK(r.payload == 0);
            break;
          }
          CHECK(r.observed == RL::State::Alive);
          CHECK(r.payload >= 2 || r.payload >= 1);
          const auto rel = lease.Release();
          CHECK(rel.committed);
          if (rel.observed == RL::State::Dead) {
            CHECK(rel.payload == 0);
            destroy_wins.fetch_add(1, std::memory_order_relaxed);
          }
        }
      });
    }

    // Release the initial owner reference concurrently with borrowers.
    const auto owner_rel = lease.Release();
    CHECK(owner_rel.committed);
    if (owner_rel.observed == RL::State::Dead) {
      CHECK(owner_rel.payload == 0);
      destroy_wins.fetch_add(1, std::memory_order_relaxed);
    }

    for (auto& b : borrowers) b.join();
    CHECK(destroy_wins.load() == 1);
    CHECK(lease.state() == RL::State::Dead);
    CHECK(lease.payload() == 0);
    CHECK(!lease.TryRetain().committed);
    CHECK(!lease.Release().committed);
  }

  // Runtime initial payload constructor (e.g. when_all with N=5 branches).
  RL::Machine countdown(5);
  CHECK(countdown.state() == RL::State::Alive);
  CHECK(countdown.payload() == 5);
  for (int i = 4; i >= 1; --i) {
    const auto r = countdown.Release();
    CHECK(r.committed);
    CHECK(r.observed == RL::State::Alive);
    CHECK(r.payload == static_cast<std::size_t>(i));
  }
  const auto last = countdown.Release();
  CHECK(last.committed);
  CHECK(last.observed == RL::State::Dead);
  CHECK(last.payload == 0);
}

void test_awaitable_concurrent() {
  for (int iter = 0; iter < 400; ++iter) {
    AW::Machine aw;
    std::atomic<int> completions{0};
    std::atomic<int> resume_wins{0};
    std::atomic<int> cancel_wins{0};

    std::thread producer([&]() {
      if (aw.Arm().committed) {
        if (aw.Resume().committed) {
          resume_wins.fetch_add(1, std::memory_order_relaxed);
          completions.fetch_add(1, std::memory_order_relaxed);
        }
      }
    });

    auto canceler = [&]() {
      if (aw.Cancel().committed) {
        cancel_wins.fetch_add(1, std::memory_order_relaxed);
        completions.fetch_add(1, std::memory_order_relaxed);
      }
    };

    std::thread c1(canceler);
    std::thread c2(canceler);
    producer.join();
    c1.join();
    c2.join();

    CHECK(completions.load() == 1);
    CHECK(resume_wins.load() + cancel_wins.load() == 1);
    CHECK(aw.is_terminal_now());
    CHECK(!aw.Arm().committed);
    CHECK(!aw.Resume().committed);
    CHECK(!aw.Cancel().committed);
  }
}

void test_rwlock_retained_writer_token() {
  RW::Machine lock;
  CHECK(!lock.ReadUnlock().committed);
  CHECK(lock.ReadLock().committed);
  CHECK(!lock.TryWriteLock().committed);
  CHECK(lock.ReadUnlock().committed);

  const auto first = lock.TryWriteLock();
  CHECK(first.committed);
  const auto retained = first.token;
  CHECK(lock.WriteUnlock(first.token).committed);
  const auto second = lock.TryWriteLock();
  CHECK(second.committed);
  CHECK(!lock.WriteUnlock(retained).committed);
  CHECK(lock.snapshot() == second.token);
  CHECK(lock.WriteUnlock(second.token).committed);
}

void test_packed_fixture() {
  using SM = jacquard::PackedFixture;
  SM::Machine machine;
  const auto initial = machine.snapshot();
  CHECK(!machine.Claim().committed);
  CHECK(machine.snapshot() == initial);
  CHECK(machine.Add().committed);
  CHECK(machine.Add().committed);
  CHECK(machine.Add().committed);
  const auto full = machine.snapshot();
  CHECK(!machine.Add().committed);
  CHECK(machine.snapshot() == full);

  const auto first = machine.Claim();
  CHECK(first.committed && first.payload == 2);
  CHECK(SM::unpack_field(first.token.raw(), SM::Field::stamp) == 1);
  CHECK(machine.Release(first.token).committed);
  CHECK(machine.Add().committed);
  const auto second = machine.Claim();
  CHECK(second.committed && second.payload == 2);
  CHECK(SM::unpack_field(second.token.raw(), SM::Field::stamp) == 0);
  CHECK(!machine.Release(first.token).committed);
  CHECK(machine.snapshot() == second.token);
  CHECK(machine.Release(second.token).committed);
  CHECK(machine.Add().committed);
  const auto third = machine.Claim();
  CHECK(third.committed && third.token == first.token);
  CHECK(machine.Release(first.token).committed);  // exact word aliases after a cycle
}

void test_rwlock_concurrent() {
  RW::Machine lock;
  std::uint64_t shared_a = 0;
  std::uint64_t shared_b = 0;
  std::atomic<bool> torn_read{false};
  std::atomic<bool> done{false};

  std::vector<std::thread> readers;
  for (int t = 0; t < 3; ++t) {
    readers.emplace_back([&]() {
      while (!done.load(std::memory_order_acquire)) {
        const auto rl = lock.ReadLock();
        CHECK(rl.committed);
        const std::uint64_t a = shared_a;
        const std::uint64_t b = shared_b;
        if (a != b) {
          torn_read.store(true, std::memory_order_relaxed);
        }
        const auto ru = lock.ReadUnlock();
        CHECK(ru.committed);
      }
    });
  }

  // Writer updates both fields under exclusive WriteLocked; TryWriteLock only
  // commits when readers == 0.
  int writes = 0;
  while (writes < 200) {
    const auto wl = lock.TryWriteLock();
    if (!wl.committed) {
      std::this_thread::yield();
      continue;
    }
    CHECK(wl.payload == 0);
    ++shared_a;
    ++shared_b;
    ++writes;
    const auto wu = lock.WriteUnlock(wl.token);
    CHECK(wu.committed);
    // Reusing the already-released token must fail safely.
    CHECK(!lock.WriteUnlock(wl.token).committed);
  }

  done.store(true, std::memory_order_release);
  for (auto& r : readers) r.join();
  CHECK(!torn_read.load());
  CHECK(shared_a == 200);
  CHECK(shared_b == 200);
  CHECK(lock.state() == RW::State::Unlocked);
  CHECK(lock.payload() == 0);
}

}  // namespace

int main() {
  test_flow_controller_reentrant_aba();
  test_flow_controller_concurrent_stress();
  test_close_gate_concurrent();
  test_oneshot_concurrent();
  test_ref_lease_concurrent();
  test_awaitable_concurrent();
  test_rwlock_retained_writer_token();
  test_rwlock_concurrent();
  test_packed_fixture();
  std::printf("test_atomic passed\n");
  return 0;
}
