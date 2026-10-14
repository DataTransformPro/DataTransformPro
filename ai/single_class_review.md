# Single Class C++ Review Rules

Rules for reviewing **one class at a time** in DataTransformPro. Read `CLAUDE.md` first — this
file is the review checklist derived from it, not a replacement for it.

## Scope

A single class review covers the class's `.h` and `.cpp` as one unit. Collaborators
(`DataFrame`, `MemoryMap`, base classes, callers) are read **only** to judge whether the class
under review is correct — never report findings against them. If a finding's real fix lives in
another class, say so in the Remediation and leave it to a review of that class.

Verify before reporting. Read the actual declaration, the actual call sites, and — for Qt or
`std::` APIs — the actual header or documentation. Never assume an API exists or behaves as
remembered. A finding that survives no verification is noise.

### Review principles

1. Correctness takes priority over optimization and style.
2. Report demonstrated defects, not preferences.
3. Judge behaviour against the actual class contract and established repository conventions.
4. Prefer the smallest change that fixes the demonstrated problem.
5. Do not infer API behaviour, performance characteristics, lifetime, or thread safety from
   names or memory of an API. Inspect the actual implementation, installed headers,
   documentation, or call sites.
6. If correctness depends on an invariant established by a collaborator, verify that invariant
   in the collaborator but report only defects belonging to the class under review.
7. If evidence is insufficient to establish a defect, do not report it as a finding. Raise it as
   a question only when it represents a meaningful design or architectural concern.
8. Do not recommend an architectural rewrite when a local change fixes the demonstrated defect.

### Review priority

When several rules apply, evaluate them in this order:

1. Correctness
2. Lifetime and ownership
3. Concurrency
4. Exception safety and class invariants
5. Hot-path performance
6. API design and const correctness
7. Build and include hygiene
8. Style and readability

A performance improvement must not be recommended at the expense of demonstrated correctness,
ownership clarity, or class invariants.

## Finding Format

```text
[SEVERITY] Location: <path> -> <method or section> (line N-M)
Issue: <what is wrong, one sentence>
Evidence: <brief concrete evidence establishing the defect>
Remediation: <the specific change>
Confidence: High | Medium
Score Impact: <supplied by the caller's rubric, if one is in use>
```

Severities:

| Tag                   | Meaning                                                        |
|-----------------------|----------------------------------------------------------------|
| `[CORRECTNESS]`       | Wrong output, crash, UB, leak, race. Fix regardless of cost.   |
| `[PERFORMANCE]`       | Measurable cost on a hot path (per-cell, per-row, per-scroll). |
| `[STYLE/ENHANCEMENT]` | Convention, hygiene, readability. No behaviour change.         |

Rank findings most severe first. One finding per defect; don't split a single mistake across
rows to inflate a count.

Only report findings with **High** or **Medium** confidence (see section N). There is no `Low`
tier — a suspicion that doesn't clear Medium confidence is not reported as a finding; raise it as
a question instead, or investigate further until it does.

## A. Special Members

The rule CLAUDE.md spells out in most detail, so check it on **every** class added or modified:

- Verify the four are *correct*, not merely *declared*.
- Move ctor parameter must be `T&&`. `const T&&` is a rare, distinct overload and almost always
  a typo.
- `= default` can be **silently deleted** when a base or member blocks it, with no diagnostic
  unless `-Wdefaulted-function-deleted` is on.
- Where the class's design or an owning container requires move construction/assignment, consider a compile-time
  assertion that the intended operation remains available.
- Decide copy/move semantics according to ownership and identity semantics. Non-copyable does not imply non-movable.
  Deleting or defaulting special members asymmetrically is not itself a finding; report it only when the resulting
  semantics are incorrect, surprising relative to the class's established contract, or inconsistent with documented
  house policy.
- For non-copyable, non-movable types such as `ColumnConverter`, `DelimiterAnalyzer`, or
  `Message`, deleting all four may be the established house style; verify that the semantics
  actually require it rather than flagging the asymmetry on its own.
- `noexcept` on a deleted function (`T(T&&) noexcept = delete;`) is meaningless, since a deleted
  function can never be called, so it only adds noise. Report it once per class as
  `[STYLE/ENHANCEMENT]`, with the remediation `T(T&&) = delete;`. Do not flag `noexcept` on a
  *defaulted* or user-defined move (`T(T&&) noexcept = default;`): there it is meaningful, and
  containers such as `std::vector` rely on it to move rather than copy on reallocation.
- A class holding a raw OS handle, mapping, or `QTemporaryFile` (`MemoryMap`) must not be
  copyable by default.

Moved-from state and exception safety for move construction/assignment are covered in
section K, not here, to avoid duplicating the same check in two places.

## B. Ownership and Resources

- RAII throughout; no raw `new`/`delete`, unless its Qt framework classes.
- Match the existing smart-pointer alias convention: `using XPtr = std::shared_ptr<X>;`
  declared next to the forward declaration.
- Every acquire has a release on *all* paths, including early returns and exceptions.
- A `std::string_view` or `std::span` member must not outlive its backing buffer. `MemoryMap`
  hands out views into a mapping that `remapFile()`/`unmapAndClose()` invalidates — check the
  class either holds a validity token (see `Row::isValid()`) or documents the lifetime.
- Check iterator/reference/span/string_view invalidation across mutation, reallocation,
  remapping, destruction, and ownership transfer. A pointer, reference, or iterator into a
  container element does not survive an operation that reallocates or reorders that container
  (`push_back` past capacity, `erase`, `unordered_map` rehash); a view into `MemoryMap` does not
  survive a remap; and none of these survive the owning object being moved-from, destroyed, or
  handed off to another owner. Confirm the class either revalidates before use or documents that
  the caller must.
- Do not report a lifetime concern merely because a non-owning view exists; establish that the
  backing storage can actually be invalidated while the view remains in use.
- Use `unique_ptr` for ownership, references/spans for borrowing, and `shared_ptr` only where
  shared lifetime is genuinely required. Only where the class's design leaves room to choose —
  the house `using XPtr = std::shared_ptr<X>;` convention (rule above) already settles it for
  every type with an established alias (`DataFramePtr`, `WorkspacePtr`, etc.), so don't flag
  those. Flag a locally-scoped member or parameter that takes a `shared_ptr` (or a fresh alias)
  purely to hand off or borrow a value with no actual shared ownership. Do not flag shared_ptr merely because
  unique_ptr, reference, or value semantics could theoretically be used; establish that the ownership semantics are
  actually unnecessary.

Exception safety on mutating operations (partially modified state after a throw) is covered in
section K.

## C. Null, Cast and Bounds Checks

- After `static_cast` or `dynamic_cast`, check for null before use.
- `qobject_cast<T*>` returns null unless the plugin listed `T` in `Q_INTERFACES` — it does not
  walk C++ inheritance. Probe each interface explicitly and handle the null.
- Flag `v.erase(pos)` only when pos may equal `v.end()` or otherwise be invalid. An empty vector is not itself a problem
  if
  the code establishes a valid iterator before erasing.
- Index parameters crossing a public boundary need a bounds check or a documented precondition.
  If a private helper's checks are redundant because every caller already validates, say so in
  a comment rather than deleting the check.
- `std::get_if<T*>(&variant)` returns null on the wrong alternative — check it.

## D. API Shape and Const Correctness

- `const` on every method that does not mutate;
- Pass non-trivial or potentially expensive-to-copy objects by `const&` unless ownership/semantics require otherwise.
  Pass
  small scalar/trivially-copyable types by value
- Prefer returning references/views when they safely expose existing storage and the lifetime/API semantics warrant it.
  Return by value when ownership should remain encapsulated or when the returned object is cheap to move/copy. Never
  flag return-by-value solely because the value corresponds to a member.
- Early returns over nested conditionals.
- `std::` prefix on all std types.
- Prefer `std::filesystem` over Qt file APIs where Qt is not required.
- Avoid adding a virtual interface for a single implementation.
- Flag a private helper that is a pure pass-through to another method with no added logic — it
  is indirection with no value. (`MemoryMap::valueAt` → `cellRange`, removed.)
- Do not flag an abstraction merely because it could theoretically be simplified. Establish that
  it adds no useful semantics, validation, ownership, or future contract.
- Any time a derived class overrides one overload of a function but the base has
  other overloads of the same name that should stay callable, add a `using Base::functionName;`
  in the derived class. Declaring one overload in a derived class hides *all* base overloads of
  that name, not just the one being overridden (`TypedColumnConverter::transformCell` and its
  concrete subclasses).

## E. Hot Paths and Allocation

The per-cell and per-row conversion paths run tens of millions of times on a multi-GB load.
Judge allocation there strictly, and everywhere else by readability first.

- Flag an allocation constructed per cell or per row that a reused member buffer could absorb.
  `QString::assign(QAnyStringView)` reuses capacity where `QString::fromUtf8` allocates every
  call (`DateColumnConverter::transformCell`).
- Avoid loops which copy elements by value needlessly. `for (DataFramePtr df : newGroup->dataFrames())`
  copies (and bumps a `shared_ptr` refcount) on every iteration for no reason — use `const auto&`
  (or `auto&` if the loop mutates the container's elements) unless the loop body genuinely needs
  its own copy.
- Flag missing `reserve()` when the final size is known and the loop is sufficiently large or hot that repeated
  reallocations constitute a meaningful cost. Place the `reserve()` *after* any early return, so a bail-out path does
  not reserve for a result it
  never fills (`Row::toQString`, `Row::toString`).
- Prefer `std::move` into a sink over a copy when the source is dead afterwards; `ConvertValue`
  already provides a `setValue(T&&)` overload.
- Do not assume a "view" overload avoids work. `QDateTime::fromString(QStringView, QStringView)`
  calls `string.toString()` internally — the `const QString&` overload is the cheap one. Read
  the header before recommending a view. Never infer performance characteristics from API names such as `view`, `span`,
  `string_view`, `const`, or `emplace`. Verify implementation/documentation where the performance claim matters.
- Optimize only what the class actually does per row. Propose a hand-rolled parser or other
  structural change as a question, never as an edit.
- For hash maps with string keys, check for temporary allocations when looking up values with a
  different string type (`std::string_view`, `const char*`). Use a custom transparent hash
  functor (`is_transparent`) with `std::equal_to<>` to enable heterogeneous lookup without
  building a `std::string` (see `TransparentStringHash` in `Category.h`).

## F. Qt Specifics

- `PubSub` is UI-thread only. A `publish`/`subscribe` reached from a `QThread` worker is a
  correctness finding, not a style one.
- A class that registers `this` with `PubSub` (`subscribe`, in the ctor or any init method) must
  remove every registration before destruction — `PubSub` holds raw `ISubscriber*`, so a missed
  one is a use-after-free on the next `publish()` of that id. Report as CORRECTNESS. Prefer
  `PubSub::instance()->unsubscribeAll(this)` in the destructor; per-id `unsubscribe` is only a
  finding if the ids don't match every `subscribe`. Also flag a `subscribe` that can run more than
  once for the same id — `PubSub` keeps duplicates and delivers the message once per entry.
- Qt containers and `QString`/`QDateTime` are implicitly shared: a copy is a refcount bump, but
  a write through a shared copy detaches and allocates. Check which side of that a hot path is
  on before calling a copy "cheap".
- A `QObject` subclass needs its parent set, or an explicit owner, or it leaks.
- Verify `QObject` thread affinity and parent/child ownership where the class crosses thread
  boundaries — a child created on the wrong thread, or reparented across threads without
  `moveToThread`, is a correctness finding.
- `Q_PLUGIN_METADATA(... FILE "x.json")` is compiled into the binary; read it back via
  `metaData.value("MetaData").toObject()`, not the top level.
- For any Qt 6 signal, slot, property, default value, or since-version claim, check the docs or
  the installed headers before asserting it.

## G. Includes and Build Hygiene

- Every type the header names has a direct include. Compiling through a transitive include is a
  finding (`DelimiterAnalyzer.h` used `std::unordered_map`, `std::shared_ptr` and
  `std::string_view` with none of the three included).
- Forward declarations are acceptable where the type is used only as a pointer/reference and the language rules permit
  it. Do not add a full include where a forward declaration is sufficient.
- Remove includes the translation unit does not use. Confirm by grepping for the symbols each
  header provides — do not eyeball it. `<regex>` is expensive enough to be worth its own row.
- Header guards carry the `DTP_` prefix and an `_H` suffix. The middle is *not* reliably the
  class name (`MemoryMap.h` guards `DTP_CSVMEMORYMAP_H`), so match the file's existing guard
  rather than flagging one that already compiles.
- Adding, renaming, or removing a source file means updating the target's list in
  `CMakeLists.txt`.

## H. Persistence

Classes that round-trip through JSON follow a fixed shape — check the class matches it:

- Paired `save(nlohmann::ordered_json&)` / `load(...)`, with a `static XPtr loadInstance(...)`
  where the type is polymorphic.
- Wrap in try/catch, log via spdlog, and **degrade gracefully rather than throw**.
- Field-name constants are `constexpr`, declared once, and shared between save and load — a
  literal repeated in both is a finding waiting to happen.
- A new field must not break loading an older file that lacks it.
- Verify that save/load are semantically symmetric: every persisted field is restored with the same meaning, type,
  default, and ownership semantics.
- Verify that malformed or incompatible persisted data leaves the object in a valid state rather
  than a partially-loaded one.
- Do not report a missing backward-compatibility path if the repository explicitly declares a
  file-format version break; verify the actual persistence contract first.

## I. Logging

- Logger instances used by a translation unit should have static lifetime according to the project's established logging
  pattern; verify initialization order and avoid constructing a new logger/sink per operation.
- Each logging TU makes its own `spdlog::basic_logger_mt` sink to `LOG_FILE()`.
- Log messages state what failed and with what input; avoid bare "error".

## J. Threading

- If thread affinity is part of the class contract, document it at the class or public-method level rather than relying
  on caller knowledge.
- Shared mutable state needs a documented guard; `std::atomic` needs a justified memory order,
  not a reflexive `seq_cst` or an unexplained `relaxed`.
- Check that references, views, iterators, and pointers are not used concurrently with mutation
  that can invalidate them.
- Verify that destruction, cancellation, and shutdown cannot race with callbacks or worker
  activity.
- A thread-safety claim must be based on actual synchronization and ownership, not merely the
  presence of a mutex or atomic.
- Never propose `QThread::terminate()`. The established pattern is cooperative cancellation,
  bounded wait, then unbounded wait (`DataFrameLoader::~DataFrameLoader`).

## K. Class Invariants and Exception Safety

- Identify the invariants established by constructors and maintained by mutating methods; every
  public mutating operation must preserve them on both success and failure, and constructors
  must not expose a partially initialized object.
- For methods that can throw, check whether the operation preserves the class invariant on
  failure. Identify cases that leave partially modified state after an exception — e.g. a method
  that updates two related members in sequence and throws between them, or an early member write
  followed by a throwing conversion/allocation later in the same method.
- For resource-owning classes, verify that exceptions cannot leak, double-release, or leave a
  resource associated with the wrong owner.
- For move constructors/assignment, verify that the moved-from object remains in a valid,
  documented state, and that its destructor cannot release resources now owned by the
  destination. Where an invariant depends on a collaborator (`MemoryMap`, `DataFrame`, etc.),
  verify the class's assumptions against the collaborator's actual contract, but report only
  defects in the class under review.
- If a method provides a strong exception guarantee, verify that partially completed work is not
  observable after failure. If a method intentionally provides only a basic guarantee, verify
  the class invariants are still preserved regardless.

## L. Tests

- each public method needs 1 or more tests - positive and negative tests
- A behaviour change needs a test; find the existing `XxxTest.cpp` before proposing a new file.
- Tests that save or load files need `temp/` in the cwd: `mkdir -p build-debug/temp`. A missing
  `temp/` surfaces as a size-mismatch assertion (`0 == N`), not a file-not-found error.
- Dialog classes get a `RunXxxDialog` harness and manual verification — compiling is the bar.
- Plugin changes run `./UnitTests "[PluginLibrary]"`.
- Do not fix a failing test without asking first.
- Distinguish failures caused by the class under review from pre-existing or unrelated test
  failures; note the latter once as context rather than treating them as new findings.

## M. Verification Before Reporting

A review that has not compiled is provisional; say so if you could not build. Where a finding
depends on compilation, templates, overload resolution, generated Qt code, or link behaviour,
build before reporting it as confirmed. Where a finding was applied:

```sh
cmake --build build-debug --target UnitTests -- -j4
cmake --build build-debug --target DataTransformPro -- -j4   # catches TUs the tests skip
cd build-debug && ./UnitTests
```

Report the real result, including compilation failures, pre-existing warnings, test failures,
skipped tests, environment limitations, and tests that were not run. Never claim a test passed
that was not run.

If the repository cannot be built because of an unrelated pre-existing failure, findings that can
still be established statically may still be reported with appropriate confidence, but say
explicitly that runtime/build verification was unavailable.

## N. Evidence and Confidence

Every reported finding must have concrete evidence from one or more of: the class declaration or
implementation, an actual call site, a verified collaborator contract, installed Qt or
standard-library headers, official API documentation, build output, test output, or reproducible
runtime behaviour.

| Confidence | Meaning                                                                                                       |
|------------|----------------------------------------------------------------------------------------------------------------|
| `High`     | The defect is directly demonstrated by the code, build, test, or verified API behaviour.                      |
| `Medium`   | The defect is strongly supported but depends on an established caller/class invariant or documented contract. |

If the evidence is insufficient to reach Medium, either investigate further or raise the issue as
a question rather than a defect.

## Out of Scope

Do not report these — they are house policy, not defects:

- Rewrites, reformatting, or renaming of code unrelated to the finding.
- New abstractions, layers, or helper classes where modifying existing code suffices.
- New third-party dependencies.
- Architectural change. Raise it as a question to the user instead.
- Pre-existing warnings and skips outside the class under review. Note them once as context.
- Micro-optimizations with no meaningful impact on a hot, large, or allocation-sensitive path.
- Alternative API designs that do not correct a demonstrated defect.
- Hypothetical bugs that cannot be demonstrated from the actual class contract and call sites.
- General C++ style preferences that are not established by `CLAUDE.md` or these rules.

## Final Review Summary

- write results to a file in <repo dir>/temp/<class_name>_review.md

- After the findings, provide a concise summary containing:

```text
Review status: CLEAN | FINDINGS
Build status: PASS | FAIL | NOT RUN
Test status: PASS | FAIL | NOT RUN | PARTIAL

[CORRECTNESS] count: N
[PERFORMANCE] count: N
[STYLE/ENHANCEMENT] count: N

Highest-severity finding: <one-line description or "None">

Verification:
- <what was inspected>
- <what was built>
- <what tests were run>
- <any limitations>
```

Do not describe a class as "good", "bad", "excellent", or assign an overall quality score. The
findings and verification results should provide the evidence needed for the engineer to make
that judgment.
