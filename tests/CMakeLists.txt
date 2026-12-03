function(jacquard_runtime_test name)
  add_executable(${name} ${ARGN})
  target_link_libraries(${name} PRIVATE jacquard::jacquard)
  target_include_directories(${name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
  jacquard_strict_cxx14(${name})
  add_test(NAME ${name} COMMAND ${name})
  set_tests_properties(${name} PROPERTIES LABELS runtime)
endfunction()

jacquard_runtime_test(test_machine test_machine.cpp)
jacquard_runtime_test(strict_ok strict_ok.cpp)
jacquard_runtime_test(link_odr link_odr_a.cpp link_odr_b.cpp)
jacquard_runtime_test(test_contracts test_contracts.cpp)
jacquard_runtime_test(test_hook_results test_hook_results.cpp)

include(CheckCXXCompilerFlag)
check_cxx_compiler_flag(-fno-exceptions JACQUARD_HAS_FNO_EXCEPTIONS)
if(JACQUARD_HAS_FNO_EXCEPTIONS)
  jacquard_runtime_test(test_machine_noexcept test_machine.cpp)
  jacquard_runtime_test(strict_ok_noexcept strict_ok.cpp)
  jacquard_runtime_test(link_odr_noexcept link_odr_a.cpp link_odr_b.cpp)
  jacquard_runtime_test(test_hook_results_noexcept test_hook_results.cpp)
  foreach(name IN ITEMS test_machine_noexcept strict_ok_noexcept link_odr_noexcept test_hook_results_noexcept)
    target_compile_options(${name} PRIVATE -fno-exceptions)
    set_tests_properties(${name} PROPERTIES LABELS "runtime;noexceptions")
  endforeach()
endif()

# A negative compilation must fail for the intended diagnostic. Each case
# gets an independent target and log, so parallel CTest is safe.
function(jacquard_negative name source diagnostic)
  set(args)
  foreach(definition IN LISTS ARGN)
    list(APPEND args --define "${definition}")
  endforeach()
  if(MSVC)
    set(style msvc)
  else()
    set(style gnu)
  endif()
  add_test(NAME negative.${name}
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/compile_negative.py"
      --compiler "${CMAKE_CXX_COMPILER}" --style "${style}"
      --source "${source}" --include "${PROJECT_SOURCE_DIR}/include"
      --include "${CMAKE_CURRENT_SOURCE_DIR}" --expect "${diagnostic}"
      --output "${CMAKE_CURRENT_BINARY_DIR}/compile-negative/${name}.log" ${args})
  set_tests_properties(negative.${name} PROPERTIES LABELS compile-negative TIMEOUT 60)
endfunction()

jacquard_negative(missing_hook "${CMAKE_CURRENT_SOURCE_DIR}/strict_missing.cpp" "trans_t<.*Failed.*Retry.*Cancelled")
jacquard_negative(missing_guard "${CMAKE_CURRENT_SOURCE_DIR}/strict_missing_guard.cpp" "guard_t<")
jacquard_negative(dead_branch "${CMAKE_CURRENT_SOURCE_DIR}/dead_branch.cpp" "non-final branch")
jacquard_negative(missing_payload "${CMAKE_CURRENT_SOURCE_DIR}/payload_missing.cpp" "missing declared payload")
jacquard_negative(wrong_typed_payload "${CMAKE_CURRENT_SOURCE_DIR}/payload_wrong.cpp" "payload type must match declared payload")
jacquard_negative(wrong_event_payload "${CMAKE_CURRENT_SOURCE_DIR}/payload_wrong.cpp" "payload type must match declared payload" JACQUARD_TEST_EVENT_OBJECT)
jacquard_negative(incomplete_rulebook "${CMAKE_CURRENT_SOURCE_DIR}/rulebook_missing.cpp" "trans_t<.*Connecting.*Connected.*Open")
jacquard_negative(void_hook_result "${CMAKE_CURRENT_SOURCE_DIR}/hook_wrong_result.cpp" "trans_t handler must return bool" JACQUARD_VOID_HOOK)
jacquard_negative(int_hook_result "${CMAKE_CURRENT_SOURCE_DIR}/hook_wrong_result.cpp" "trans_t handler must return bool")
jacquard_negative(void_hook_dispatch "${CMAKE_CURRENT_SOURCE_DIR}/hook_wrong_result.cpp" "trans_t handler must return bool" JACQUARD_VOID_HOOK JACQUARD_DISPATCH_ONLY)
jacquard_negative(unknown_terminal "${PROJECT_SOURCE_DIR}/tools/emit_tla.cpp" "UnknownTerminal" "SM_DEF=\"models/lifecycle.inc\"" JACQUARD_BAD_TERMINAL=UnknownTerminal)
jacquard_negative(count_terminal "${PROJECT_SOURCE_DIR}/tools/emit_tla.cpp" "TERMINAL must name a declared state" "SM_DEF=\"models/lifecycle.inc\"" JACQUARD_BAD_TERMINAL=COUNT)

function(lifecycle_emitter name terminals)
  jacquard_add_emitter(model_${name} "models/lifecycle.inc" ${ARGN})
  target_include_directories(model_${name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
  add_test(NAME schema.${name}
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tla.py" generate
      --emitter "$<TARGET_FILE:model_${name}>" --output "${CMAKE_CURRENT_BINARY_DIR}/schema/${name}"
      --terminals "${terminals}")
  set_tests_properties(schema.${name} PROPERTIES LABELS generator)
endfunction()

lifecycle_emitter(healthy "{\"Done\"}")
lifecycle_emitter(missing_completion "{\"Done\"}" JACQUARD_MISSING_COMPLETION)
lifecycle_emitter(selfloop_completion "{\"Done\"}" JACQUARD_SELFLOOP_COMPLETION)
lifecycle_emitter(allowed_terminal_selfloop "{\"Done\"}" JACQUARD_TERMINAL_SELFLOOP)
lifecycle_emitter(omitted_terminals "{}" JACQUARD_OMIT_TERMINALS)
lifecycle_emitter(early_completion "{\"Done\"}" JACQUARD_EARLY_COMPLETION)

jacquard_add_emitter(model_spin "selfloop.inc")
target_include_directories(model_spin PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME schema.spin COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/tla.py" generate
  --emitter "$<TARGET_FILE:model_spin>" --output "${CMAKE_CURRENT_BINARY_DIR}/schema/spin" --terminals "{}")
set_tests_properties(schema.spin PROPERTIES LABELS generator)

jacquard_add_tla_test(NAME tla.healthy EMITTER model_healthy)
jacquard_add_tla_test(NAME tla.allowed_terminal_selfloop EMITTER model_allowed_terminal_selfloop)
foreach(name IN ITEMS spin missing_completion selfloop_completion omitted_terminals)
  jacquard_add_tla_test(NAME tla.${name} EMITTER model_${name} EXPECT_INVARIANT NoStuck)
endforeach()

# An upstream business invariant, independent of the generated NoStuck check.
jacquard_add_tla_test(NAME tla.business_safe EMITTER model_healthy
  MODULE models/LifecycleProperties.tla CONFIG models/Business.cfg)
jacquard_add_tla_test(NAME tla.early_completion_structural_safe EMITTER model_early_completion)
jacquard_add_tla_test(NAME tla.early_completion EMITTER model_early_completion
  MODULE models/LifecycleProperties.tla CONFIG models/Business.cfg EXPECT_INVARIANT DoneRequiresComplete)
jacquard_add_tla_test(NAME tla.done_witness EMITTER model_healthy
  MODULE models/LifecycleProperties.tla CONFIG models/Witness.cfg EXPECT_INVARIANT NeverDone KIND witness)

# Atomic single-word concurrent state machine tests and TLC models.
find_package(Threads REQUIRED)
jacquard_runtime_test(test_atomic test_atomic.cpp)
target_link_libraries(test_atomic PRIVATE Threads::Threads)
if(JACQUARD_HAS_FNO_EXCEPTIONS)
  jacquard_runtime_test(test_atomic_noexcept test_atomic.cpp)
  target_link_libraries(test_atomic_noexcept PRIVATE Threads::Threads)
  target_compile_options(test_atomic_noexcept PRIVATE -fno-exceptions)
  set_tests_properties(test_atomic_noexcept PROPERTIES LABELS "runtime;noexceptions")
endif()

jacquard_negative(atomic_wait_on_terminal "${CMAKE_CURRENT_SOURCE_DIR}/atomic_bad_wait.cpp" "Invalid atomic operation")
jacquard_negative(atomic_narrow_epoch "${CMAKE_CURRENT_SOURCE_DIR}/atomic_bad_epoch.cpp" "EPOCH requires at least 30 payload bits")
jacquard_negative(atomic_field_overflow "${CMAKE_CURRENT_SOURCE_DIR}/atomic_bad_fields.cpp" "FIELD widths must be positive and fit")
jacquard_negative(atomic_duplicate_field_rule "${CMAKE_CURRENT_SOURCE_DIR}/atomic_bad_fields.cpp" "Invalid atomic operation" DUPLICATE_RULE)

jacquard_add_atomic_emitter(emit_atomic_flow_controller "jacquard/flow_controller.inc")
jacquard_add_atomic_emitter(emit_atomic_close_gate "jacquard/close_gate.inc")
jacquard_add_atomic_emitter(emit_atomic_oneshot "jacquard/oneshot.inc")
jacquard_add_atomic_emitter(emit_atomic_ref_lease "jacquard/ref_lease.inc")
jacquard_add_atomic_emitter(emit_atomic_awaitable "jacquard/awaitable.inc")
jacquard_add_atomic_emitter(emit_atomic_rwlock "jacquard/rwlock.inc")
jacquard_add_atomic_emitter(emit_atomic_packed_fixture "models/packed_fixture.inc")
target_include_directories(emit_atomic_packed_fixture PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

jacquard_add_tla_test(NAME tla.atomic.flow_controller EMITTER emit_atomic_flow_controller WORKERS 4)
jacquard_add_tla_test(NAME tla.atomic.close_gate EMITTER emit_atomic_close_gate WORKERS 2)
jacquard_add_tla_test(NAME tla.atomic.oneshot EMITTER emit_atomic_oneshot)
jacquard_add_tla_test(NAME tla.atomic.ref_lease EMITTER emit_atomic_ref_lease
  MODULE models/RefLeaseProperties.tla CONFIG models/RefLeaseProperties.cfg WORKERS 2)
jacquard_add_tla_test(NAME tla.atomic.awaitable EMITTER emit_atomic_awaitable WORKERS 2)
jacquard_add_tla_test(NAME tla.atomic.rwlock EMITTER emit_atomic_rwlock
  MODULE models/SpinRWLockProperties.tla CONFIG models/SpinRWLockProperties.cfg WORKERS 2)
jacquard_add_tla_test(NAME tla.atomic.rwlock_before_cycle EMITTER emit_atomic_rwlock
  MODULE models/SpinRWLockBeforeCycle.tla CONFIG models/SpinRWLockBeforeCycle.cfg
  SUPPORT_MODULES models/SpinRWLockProperties.tla WORKERS 2)
jacquard_add_tla_test(NAME tla.atomic.rwlock_replay_witness EMITTER emit_atomic_rwlock
  MODULE models/SpinRWLockBeforeCycle.tla CONFIG models/SpinRWLockReplayWitness.cfg
  SUPPORT_MODULES models/SpinRWLockProperties.tla
  EXPECT_INVARIANT NoReplayMiss KIND witness WORKERS 2)
jacquard_add_tla_test(NAME tla.atomic.rwlock_wrap_witness EMITTER emit_atomic_rwlock
  MODULE models/SpinRWLockProperties.tla CONFIG models/SpinRWLockWrapWitness.cfg
  EXPECT_INVARIANT NoStaleTokenCommit KIND witness WORKERS 2)
jacquard_add_tla_test(NAME tla.atomic.packed_fixture EMITTER emit_atomic_packed_fixture
  MODULE models/PackedFixtureProperties.tla CONFIG models/PackedFixtureProperties.cfg WORKERS 2)
jacquard_add_tla_test(NAME tla.atomic.rwlock_broken_writer EMITTER emit_atomic_rwlock
  MODULE models/SpinRWLockBrokenWriter.tla CONFIG models/SpinRWLockBrokenWriter.cfg
  EXPECT_INVARIANT WriterExcludesReaders WORKERS 2)
jacquard_add_tla_test(NAME tla.atomic.flow_controller_aba_witness EMITTER emit_atomic_flow_controller
  MODULE models/FlowControllerWitness.tla CONFIG models/FlowControllerWitness.cfg
  EXPECT_INVARIANT NoReentrantAbaSetup KIND witness WORKERS 4)
jacquard_add_tla_test(NAME tla.atomic.flow_controller_broken_unlock EMITTER emit_atomic_flow_controller
  MODULE models/FlowControllerBrokenUnlock.tla CONFIG models/FlowControllerBrokenUnlock.cfg
  EXPECT_INVARIANT NoStaleTokenCommit WORKERS 4)
