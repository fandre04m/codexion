# Codexion — Working Plan

> Living document. Keep completed items checked, revise an item before changing
> its scope, and delete stale notes instead of letting this become a history log.
>
> Use `CODEXION_LEARNING_NOTES.md` alongside this plan for plain-language
> explanations and the implementation journal.

## Current snapshot — 2026-12-02

The current program parses arguments, initializes the simulation and its
coders and dongles, then cleans up and exits. It has a monotonic millisecond
helper, logger, stop helper, interruptible waits, heap scheduler, pair release,
and a single-coder helper. Focused helper and threaded scheduler tests passed;
`main` does not start simulation threads. The next phase is worker and monitor
integration, including initialization of each coder's compile-start reference. An example invocation is:

```sh
./codexion 5 800 100 100 100 5 50 fifo
```

The initialization and failure-path test results recorded in Phase 2 are
from the earlier work session; they have not been rerun in this documentation
update.

## Requirement audit

| Area | Status | Evidence / gap |
| --- | --- | --- |
| C / compiler flags / required Make rules | Met so far | C, strict flags, the required Make rules, and `.PHONY: all` are present. |
| No global variables | Met so far | State is carried through `t_sim`; preserve this rule. |
| Exact eight required arguments | Met | `main` requires `ac == 9`; parser recognizes seven numeric fields plus `fifo`/`edf`. |
| Robust argument validation | Partial | Negative, malformed, overflow, zero coders, and bad schedulers are rejected. Other numeric fields currently accept zero; decide whether that is the intended policy. |
| Simulation data ownership | Partial | Arrays and elements are initialized and freed; `main` checks initialization. Thread ownership and joins remain. |
| One thread per coder | Missing | No worker entry point or thread creation in the flow. |
| Separate burnout monitor | Missing | Deadline and stop fields exist; no monitor or compile-start coordination is implemented. |
| Two-dongle acquisition / one-coder case | Partial | Pair grant/release and the single-coder helper have focused tests; worker and monitor integration is missing. |
| Mandatory cooldown | Partial | Release and scheduler waits handle `ready_at`; focused threaded tests passed, full simulation remains untested. |
| FIFO and EDF arbitration with custom heap | Partial | Heap and scheduler helpers are implemented and have focused tests; full fairness and liveness remain unverified. |
| Deadlock / starvation prevention | Partial | Pair decisions use a shared lock and focused tests passed; end-to-end liveness remains unverified. |
| Serialized exact state logs | Partial | Normal logger and basic concurrent stop suppression tested; burnout path and full action ordering remain incomplete. |
| Stop on death or all required compiles | Partial | `record_stop` records and broadcasts a first stop; monitor and completion decisions are missing. |
| Cleanup and partial-init safety | Partial | Stage/count-based cleanup covers current resources; recorded injected failure tests passed. Thread joins and their failure paths remain. |
| README required content | Missing | It has the required opening line and base headings, but Description is empty; usage, blocking cases, and synchronization sections are absent/incomplete. |

## Implementation order

### 1. Understand the rules and build the small foundations

This is a learning checkpoint, not a demand to know the design already. We
will discuss one item at a time, add the agreed rule here in plain language,
and only then write its smallest supporting code and test it. Do not add worker
or scheduler behaviour until every conceptual box is checked and its
explanation makes sense.

- [x] **Why shared state needs protection.** We understand that two threads
  reading/changing the same shared value without coordination can race and
  produce unreliable behaviour.
- [x] **Map shared state to protection.** Final map: the state/scheduler mutex
  protects stop state, coder deadlines/completion state, the finished-coder
  count, scheduler heap/requests/grants, and any reservations. Each dongle mutex
  protects its own `in_use` and `ready_at` physical state. Parsed settings are
  immutable after startup and need no mutex. Scheduler pair actions lock state
  first, then the left and right dongles; pair actions are serialized by the
  state lock and must not take it while holding a dongle mutex.
- [x] **Mutexes.** Confirmed the basic rule: lock before examining or changing
  the data it protects; unlock immediately after the related decision is
  complete. A mutex is a key to a tiny shared notebook, not a general-purpose
  pause button.
- [x] **Condition variables.** Understood their job: a coder sleeps while a
  required condition is false (for example, its pair is not available) and is
  woken to check again when the state changes. The condition is always checked
  in a loop while holding its mutex.
- [x] **Time and deadlines.** Agreed on one elapsed monotonic millisecond
  clock using `clock_gettime(CLOCK_MONOTONIC, ...)`. `last_compile_start` is
  recorded when both dongles are exclusively assigned, immediately before
  `is compiling`; its deadline is that time plus `time_to_burnout`. The monitor
  compares this deadline with the clock. For a default `pthread_cond_timedwait`,
  calculate remaining time with the monotonic clock, then add that duration to
  a fresh `CLOCK_REALTIME` value to form its required absolute deadline; never
  pass a monotonic timestamp directly to that wait.
- [x] **Atomic pair assignment.** Understood: a scheduler-protected decision
  grants access only when both required dongles are available. A higher-priority
  request may wait for its partner, but a multi-coder worker does not hold only
  one dongle while waiting; no scheduler action can interleave with the pair
  decision. The evaluation's single-coder case is a separate exception.
- [x] **Cooldown.** Understood: releasing a dongle sets
  `ready_at = release_time + dongle_cooldown`; it cannot be assigned before
  that time even when `in_use` is false. A request may wait through the
  cooldown, and timed waiting can avoid busy polling.
- [x] **Fairness policies.** Understood the priority keys: FIFO uses request
  arrival sequence; EDF uses earlier burnout deadline. Equal EDF deadlines use
  arrival sequence, then coder ID, so runs stay deterministic.
- [x] **Partially available pairs.** Working fairness interpretation: a lower
  priority request cannot bypass a higher-priority request on a shared dongle,
  while unrelated pairs can proceed. Choose between explicit reservations and
  deriving entitlement from pending requests when designing the heap; test both
  contention and unrelated progress against the subject's wording.
- [x] **Stopping.** Agreed protocol: one protected stop state has a reason
  (`burnout` or `all_complete`), and the first valid stop decision wins. The
  monitor alone announces burnout; the worker that changes the protected
  finished-coder count to `n_coders` requests normal completion. A broadcast
  wakes every blocked worker, which releases any assigned pair safely and
  exits. Normal logs check this state, so none can follow a burnout line.

**Foundation-code checkpoint:** the Phase 1 design boxes are complete. Before
coding, discuss any remaining questions; then implement and test the smallest
reusable pieces that follow directly from them: the monotonic millisecond-time
helper and the agreed state/locking interface in the header. This is
deliberately not worker, monitor, heap, or resource-grant code; those remain
in later phases where their full prerequisites are initialized and testable.

- [x] Implement and test the monotonic millisecond-time helper, including
  elapsed time from a saved start timestamp. The user tested elapsed time;
  clock-read failure returns `-1` but has not been deliberately injected.
- [x] Declare the currently agreed shared-state and synchronization fields in
  the header; document lock ownership in the learning notes. Scheduler and
  monitor-specific fields remain for their later design checkpoints. These
  declarations do not themselves enforce the locking protocol; the current
  synchronization objects are initialized in Phase 2.

**Working locking approach:** the state/scheduler mutex protects scheduling
decisions, coder state, and stop state; its condition variable wakes waiters.
Pair grants use that mutex, then the left and right dongle mutexes. Holding
`sim_mtx` serializes pair grants; future code taking both dongle locks must
follow a compatible locking protocol. Per-dongle heaps and strict priority for pending requests are the current
working direction; validate fairness, unrelated progress, and EDF liveness
against the subject and evaluation timings as the design develops.

**Exit checkpoint — complete:** you can describe, in your own words, (1) what a mutex and
a condition variable do here, (2) why one-at-a-time acquisition can deadlock,
(3) how FIFO differs from EDF, and (4) how the monitor can safely stop every
thread. The plan records the working invariants and remaining scheduler questions.

### 2. Build safe initialization and teardown

- [x] Zero-initialize `t_sim` in `main` before parsing.
- [x] Check the existing allocation/init status in `main`; check future steps too.
- [x] Initialize the output mutex, simulation mutex and condition before threads.
- [x] Initialize every dongle's fields and mutex, tracking how many mutexes
  succeeded. Normal one- and five-dongle runs passed Valgrind; a simulated
  third-mutex failure exercised partial cleanup.
- [x] Fill coder IDs, compile counters, `sim` pointers, and circular left/right
  dongle references. The one-coder acquisition special case remains for the
  scheduler phase.
- [x] Exercise simulated failures of the simulation mutexes, condition, both
  allocations, and a dongle mutex. Cleanup uses the recorded stage/count and
  frees the arrays; Valgrind reported no memory errors in the injected runs.

**Exit checkpoint — complete:** normal initialization and the recorded injected
allocation/init failures were exercised with thread creation still disabled.

### 3. Implement logging and lifecycle primitives

**Normal logging:** `log_state` has a `sim_mtx_held` flag: it takes and
releases `sim_mtx` only when the caller does not already hold it. It checks
`end_sim`, then uses `output_mtx` for printing. Lock order is `sim_mtx` then
`output_mtx`; a caller-held `sim_mtx` remains held on return. Both flag paths
and stop suppression were checked in single-thread tests.

Normal logging checks the stop state while `sim_mtx` remains held through
printing. The monitor's authorized burnout line must still be printable after
it sets the stop state; the exact interface for distinguishing it from normal
messages remains to be designed. Monitor timing and output blocking/buffering
need further design and testing. During development, detailed runtime error
propagation is deferred: existing diagnostics help investigation, but a clock
failure currently allows an invalid timestamp and lock/output failures are not
handled. Revisit plausible failures and cleanup before evaluation.

- [x] Create the normal-message `log_state` function with a `sim_mtx_held`
  flag, stop check, elapsed timestamp, and serialized output.
- [x] Test `log_state` with `sim_mtx_held` both false and true, including
  stop suppression and the caller retaining its lock in the true case.
- [x] Test normal-line formatting and elapsed time, and suppress a line after
  stop in a temporary single-thread path; Valgrind reported no errors or leaks.
- [x] Stop helper: implement a shared
  stop request for burnout, completion, and runtime errors. Under `sim_mtx`,
  the first request sets `end_sim` and `stop_reason` and broadcasts
  `state_changed`; later requests leave the original state unchanged. A lock
  ownership flag follows the logger's caller-held contract.
- [x] Test stop requests with both lock-ownership paths and competing reasons;
  confirm only the first request reports a new stop. A separate threaded test
  confirmed a blocked waiter wakes; Valgrind reported no errors or leaks.
- [x] Implement interruptible phase waiting (compile, debug, refactor).
  User tested 200 ms and zero-duration waits, an already-stopped simulation,
  and a 1000 ms threaded wait interrupted after about 100 ms. The threaded
  test used a sleep rather than a handshake to establish waiter readiness.
- [x] Exercise concurrent normal logging and suppression after a stop. The
  user's three-thread test produced complete lines before stop, interrupted
  waits, and no normal line from the thread started afterward. Broader stress
  testing and burnout-specific ordering remain for later validation.

**Exit checkpoint — complete:** the stop helper and interruptible waits are tested, and
normal logging tests cover formatting, serialization, and stop suppression.
Burnout-output ordering and worker action order are tested in Phase 5.

### 4. Implement the scheduler and cooldown

**Working design:** request fields live directly in each coder; each dongle
has a two-slot heap of pointers to its pending coders. The coder stores the FIFO
arrival order, EDF `req_deadline` snapshot, and not-submitted/pending/granted state.
The comparator depends on the selected policy. Scheduler operations are shared
code executed by workers under `sim_mtx`, not a separate scheduler thread.

The strict per-dongle rule—grant only when the request is first for both
dongles—is a working interpretation, not a proven consequence of the subject.
Keep unrelated pairs eligible and test the policy against the evaluation timings
and EDF liveness. Whether additional reservation bookkeeping is needed remains
open; priority must not be lost merely because a request waits for its pair.

#### 4.1 Requests and data ownership

- [x] Declare and initialize coder request fields: arrival order, `req_deadline`,
  and `NOT_SUBMITTED`, `PENDING`, `GRANTED` states; initialize the shared next
  request-order counter.
- [x] Declare a two-slot coder-pointer heap and initialize its count in each
  dongle. Storage is embedded, so it needs no separate allocation or free.
- [x] Agree on the normal request lifecycle, lock ownership, and cancellation
  approach; implementation and failure handling remain to be tested.

The worker calls the scheduler at its first compile attempt and after
refactoring. Under `sim_mtx`, an eligible `NOT_SUBMITTED` request receives its
sequence and deadline snapshot, is inserted into both heaps, and becomes
`PENDING`. The keys remain unchanged while pending. A grant removes both heap
entries and changes the request to `GRANTED` as one protected decision; release
eventually returns it to `NOT_SUBMITTED`. Submission currently relies on valid
heap insertions and does not recover from an unexpected insertion failure.
Never reuse request fields while either heap refers to them.

On stop, the monitor records the stop and wakes workers. A worker whose request
is pending cancels its own request under `sim_mtx`: remove it from both heaps,
then return it to `NOT_SUBMITTED`. Stop has already broadcast, so stop-only
cleanup needs no separate notification.
Handle errors after submission with the same cleanup. A granted request is no
longer in the heaps: release its dongles instead. The one-coder path is special.
Check stop and eligibility within the protected grant decision; coordinate the
deadline check with the actual compile-start decision so an expired coder cannot
start before a delayed monitor detects burnout. Only the monitor declares and
logs burnout. Exact wake-up, error, and grant-to-compile integration remain open.

**Checkpoint:** explain the ownership and lifecycle using one coder and two
dongles; the declarations and initialization build and clean up safely.

#### 4.2 Priority and heap operations

- [x] Test the corrected `has_priority` comparator. User reports FIFO, EDF,
  and tie-breaker tests behaved as expected. FIFO uses request order; EDF uses
  the stored deadline, then sequence and coder ID.
- [x] Add `scheduler.c` to the Makefile's `SRC` list.
- [x] Implement the two-slot array-backed heap operations: insert, peek, pop,
  and removal of a specific coder for cancellation.
- [x] Test empty and single-entry heaps, insertion and removal, FIFO and EDF
  ordering, equal-deadline tie-breaks, and unchanged keys across heap operations.
  Temporary focused test harnesses passed; scheduler integration remains untested.

**Checkpoint — complete:** focused heap tests passed before scheduler grants
are added. The scheduler must preserve priority keys throughout a pending request.

#### 4.3 Submit, wait, and grant pairs

- [x] Implement submission under `sim_mtx`: check stop and request state,
  assign and increment the request number, snapshot the deadline, insert into
  both heaps, and mark the request pending. Focused sequential FIFO tests
  covered normal submissions, a repeated submission, and stop before submission.
- [x] Implement and test the priority-in-both-heaps and both-dongles-available
  helpers. Availability tests cover in-use state and cooldown boundaries.
- [x] Implement the pair grant: under `sim_mtx`, check stop and priority in
  both heaps; then lock both distinct dongles, check availability, and, if
  available, mark both in use, pop both heap entries, and mark the request
  `GRANTED`. The grant loop uses `GRANT_WAIT` internally, retries after a wait,
  and returns `GRANT_STOP` or `GRANT_OK` after releasing the locks.
- [x] Test the grant's stop, priority, occupied-dongle, cooldown, and success
  paths with a focused sequential harness, including mutex release checks.
  Concurrent worker integration remains untested.
- [ ] Test submission with concurrent workers and EDF, and verify the request
  keys remain unchanged throughout a pending request.
- [x] Implement the scheduler wait and retry flow. With `sim_mtx` held, wait
  for a notification if priority is missing or a dongle is in use; otherwise
  wait until the earliest future cooldown or a notification, and recheck.
  Focused simulated-wait tests covered the branches and cooldown selection.
- [x] Broadcast under `sim_mtx` after a successful grant and dongle release;
  `record_stop` already broadcasts. Stop-only cancellation needs no extra wake.
- [x] Implement stop-only pending-request cleanup under `sim_mtx`. A focused
  test checked removal from both heaps, preservation of other entries, state
  reset, and mutex release; worker integration remains open.
- [ ] Test real threaded wake-ups, cooldown timeouts, and missed-signal prevention.
  The timed wait converts a monotonic remaining duration to a realtime absolute
  deadline; account for realtime clock changes in its limitations.
  Focused real-thread tests passed for release wake-up, cooldown wake-up, and
  stop wake-up, with controlled waiter handshakes; broader integration remains.
- [ ] Test shared-dongle ordering, an unrelated pair progressing while another
  waits, later EDF arrivals, stop while pending, and safe removal from both heaps.
  Focused FIFO, later EDF arrival, unrelated-pair, concurrent EDF submission,
  and stopped-pending cleanup cases passed; broader coverage remains.

**Checkpoint:** focused scheduler tests show correct grants and no stuck waiters;
the full worker and monitor integration remains Phase 5.

#### 4.4 Release, cooldown, and single coder

- [x] Implement release of both granted dongles: set `ready_at` from release
  time plus cooldown, update request state, and notify waiters under `sim_mtx`.
- [x] Test release with zero and nonzero cooldown and ensure no early reuse in
  focused cases. Real-thread tests passed, including a dongle-mutex contention
  case after moving the time reading inside both dongle locks. Full worker
  integration and broader timing coverage remain open.
- [x] Implement the single-coder helper: mark and log the sole dongle, then
  wait for stop without using the pair scheduler. Focused threaded tests covered
  an unrelated broadcast, stop wake-up, and stop before entry.
- [ ] Integrate the single-coder helper with the worker and monitor in Phase 5;
  verify the sole-dongle log, timely burnout, shutdown, and cleanup.

**Exit checkpoint:** focused tests demonstrate FIFO/EDF priority, deterministic
ties, unrelated progress, correct atomic grants, cancellation, and cooldown.
The evaluation's no-burnout timings and one-coder burnout are validated once
the worker and monitor exist; their results may require revisiting the policy.

### 5. Implement workers, monitor, and completion

- [x] Implement and test the burnout decision and authorized output helpers:
  with `sim_mtx` held, `check_burnout` checks the deadline and records the
  stop; `log_burnout` prints after stop. Focused controlled-clock tests covered
  the boundary, finished coder, repeated check, and normal-log suppression.
- [x] Implement the monitor loop: scan for burnout under `sim_mtx`, then wait
  for the earliest unfinished coder's deadline or a notification. Focused
  real-thread tests covered deadline selection, updated deadlines, stop wake-up,
  already-stopped entry, and already-expired deadlines.
- [ ] Integrate and test the monitor with workers: verify that state changes
  notify it, final completion and stop happen together under `sim_mtx`, burnout
  output appears within 10 ms, and no normal line follows it. Review function
  length against the Norm.
- [ ] Start all coder threads and the separate monitor only after recording a
  common simulation start time and initializing every coder's `last_comp_start`
  from it. Submission separately snapshots `req_deadline` when needed.
- [ ] Connect grant results and cleanup to the worker. Coordinate the protected
  compile-start deadline check with the monitor, and design what happens if a
  deadline expires after grant but before `end_sim` is recorded. Release a
  granted pair on stop and clean up pending requests. Keep one coder separate.
- [ ] Worker loop: request pair → log both acquisitions → record compile start
  → log/perform compile → release pair → log/perform debug → log/perform
  refactor → repeat.
- [ ] Decide how action timestamps relate to logging, especially keeping
  `last_comp_start` and the compile log consistent. The current logger reads
  the clock after acquiring `output_mtx`; test output timing separately from
  the timestamp printed in the message.
- [ ] Increment a coder's completed-compile count under the chosen state lock;
  when every coder reaches `number_of_compiles_required`, request a normal
  stop exactly once.
- [ ] Join every successfully-created coder and the monitor, including stop and
  thread-creation failure paths, before cleanup.

**Exit checkpoint:** feasible runs finish due to the required compile count;
infeasible runs show one burnout line within the timing allowance and terminate
without hanging.

### 6. Validate, then document

- [ ] Review error handling across the project before evaluation, including
  clock, pthread, allocation, output, propagation, shutdown, and cleanup paths.
  In particular, review callers of `current_time_ms()` that do not check `-1`,
  and how a realtime-clock failure in `request_phase_wait()` reaches the simulation.
- [ ] Update `README.md` in English with a real Description, exact build/run
  syntax, an example for each scheduler, and accurate Resources/AI disclosure.
- [ ] Add the required **Blocking cases handled** section: deadlock/Coffman
  avoidance, starvation/fairness, cooldown, monitor precision, and log
  serialization.
- [ ] Add the required **Thread synchronization mechanisms** section: each
  mutex/condition, the scheduler queue, coder/monitor communication, and how
  races are prevented.
- [ ] Run `make fclean && make`, then all tests below. Run the applicable
  Norm checker before final submission.
- [ ] Build/run a sanitizer variant outside the submission flags when available
  to check leaks, use-after-free, and undefined behaviour; restore the normal
  build afterward.

## Test matrix

Run each case repeatedly (not just once); capture output and exit status.

| Purpose | Example command | Expected result |
| --- | --- | --- |
| Normal FIFO completion | `./codexion 5 800 100 100 100 3 50 fifo` | Every coder reaches 3 compiles; no burnout; program exits. |
| Normal EDF completion | `./codexion 5 800 100 100 100 3 50 edf` | Same completion property, EDF queue policy used. |
| One coder | `./codexion 1 200 100 100 100 1 0 fifo` | Cannot get two dongles; exactly one timely burnout, no hang. |
| Intentional burnout | `./codexion 5 100 100 100 100 10 0 fifo` | One burnout line no later than roughly 10 ms after its deadline. |
| Cooldown | `./codexion 2 1000 50 0 0 2 200 fifo` | Reused dongles are not taken until at least 200 ms after release. |
| FIFO contention | Repeated short-phase FIFO run | Shared-dongle grants follow request arrival order. |
| EDF contention | Use unequal `last_compile_start` values via phase timing | Earlier deadline wins; equal deadlines use the stated deterministic tie-breaker. |
| Zero values policy | `./codexion 2 0 0 0 0 0 0 fifo` | Matches the documented validation decision; never spins or hangs. |
| Bad count | `./codexion 1 2 3` | Non-zero exit and no allocation/thread work. |
| Bad numeric fields | Replace an argument with `-1`, `abc`, `12x`, or `2147483648` | Non-zero exit, clear error, no crash. |
| Bad scheduler | `./codexion 2 800 100 100 100 1 0 round_robin` | Non-zero exit and no simulation. |
| Stress | Repeat a feasible 50+ coder run for FIFO and EDF | No deadlock, starvation, crash, or interleaved logs. |

## Working rules for us

- Treat `codexion_subject.md` as the source of truth over this document if a
  wording conflict appears; update this plan immediately after resolving it.
- Complete one exit checkpoint before moving to the next section.
- Keep commits focused by phase (design/init, scheduler, lifecycle, docs/tests).
- Add a short dated note below only for a decision that changes implementation;
  remove notes that no longer affect future work.

