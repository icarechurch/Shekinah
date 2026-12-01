# Playlists Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox ( - [ ] ) syntax for tracking.

**Goal:** Replace Shekinah's single hard-coded service order with accessible, persisted playlists that support blank creation, switching, renaming, deletion, and playlist-scoped content editing without changing audience output accidentally.

**Architecture:** Keep the existing service_orders/service_order_items SQLite tables as the backward-compatible physical store, while adding playlist-oriented domain, storage-session, application-coordinator, projection, and widget contracts. Playlist selection is UI/application state; only explicit cue actions reach PresentationService's live program. The existing service-order item projection and media boundaries remain in place.

**Tech Stack:** C++20, CMake 3.28+, Qt 6.7 Widgets/Test, SQLite 3, Catch2 3, Ninja, Windows MSYS2 UCRT64.

## Global Constraints

- Work inline on the current master branch; do not create a worktree.
- Use strict TDD for every implementation slice: write a failing test, run it, implement the smallest behavior, run the focused test, then commit.
- Preserve the current Song/Sermon/Asset data and the existing service_orders physical schema.
- New playlist names are trimmed, non-empty, and unique case-insensitively within a project.
- At least one playlist must remain; the final playlist cannot be deleted.
- New playlists are blank and become active immediately.
- Switching, creating, renaming, and deleting playlists must not alter Program or Audience Output.
- Clicking a playlist item selects it and loads cues only; an explicit cue action is required to go live.
- Playlist operations must not decode media, generate thumbnails, recreate the renderer, or add polling/background workers.
- Keep regular playlist workflows within the existing 300,000,000-byte working-set budget and design for approximately 30-60% CPU usage on the user's Celeron-class workflow; report actual hardware measurements separately from proxies.
- Do not use focused tests, skipped tests, weakened assertions, swallowed failures, or disabled CI lanes.
- Each commit must compile and pass the smallest complete applicable debug and release checks.
- The implementation must produce at least 30 meaningful commits; this plan contains 34 implementation commits.

## File and responsibility map

### Domain and application

- Modify: src/core/domain/include/shekinah/domain/model.hpp to add playlist-oriented aliases and Playlist metadata while retaining service-order compatibility aliases.
- Create: src/core/application/include/shekinah/application/playlist_name_policy.hpp and src/core/application/playlist_name_policy.cpp for trim/non-empty/duplicate-name policy.
- Create: src/core/application/include/shekinah/application/playlist_selection_policy.hpp and src/core/application/playlist_selection_policy.cpp for active-playlist selection and deletion fallback.
- Modify: src/core/application/CMakeLists.txt to compile the new policy units.

### Storage

- Create: src/storage/sqlite/include/shekinah/storage/playlist_repository.hpp for the typed playlist persistence contract.
- Create: src/storage/sqlite/internal/sqlite_playlist_repository.hpp for the SQLite adapter declaration.
- Create: src/storage/sqlite/playlist_repository_catalog.cpp for list/ensure/create catalog operations.
- Create: src/storage/sqlite/playlist_repository_mutations.cpp for rename/delete operations.
- Create: src/storage/sqlite/playlist_repository_items.cpp for playlist item append/load/remove/move operations.
- Modify: src/storage/sqlite/include/shekinah/storage/project_session.hpp and src/storage/sqlite/project_session.cpp to expose playlist operations and preserve old service-order wrappers.
- Modify: src/storage/sqlite/CMakeLists.txt to compile the new adapter files.

### UI application and projections

- Create: src/ui/app/playlist_coordinator.hpp and src/ui/app/playlist_coordinator.cpp for active playlist state, CRUD, ID allocation, and playlist-scoped item mutations.
- Create: src/ui/app/playlist_refresh_coordinator.hpp and src/ui/app/playlist_refresh_coordinator.cpp for playlist/catalog/item projections with explicit preserve-program vs project-open modes.
- Modify: src/ui/app/project_operations_services.*, project_feature_services.*, project_lifecycle_coordinator.*, operator_feature_services.*, operator_page_projection_coordinator.*, and main_window.* to compose and consume the playlist boundary.
- Create: src/ui/app/main_window_playlists.cpp for playlist dialogs, confirmation, switching, and refresh handlers.

### UI widgets and dialog

- Modify: src/ui/widgets/service_order/include/shekinah/ui/service_order_widget.hpp and the focused service-order widget implementation files to expose the playlist selector and actions while preserving the item list.
- Create: src/ui/features/manage_playlist/include/shekinah/ui/playlist_name_dialog.hpp and src/ui/features/manage_playlist/playlist_name_dialog.cpp for accessible validated name entry.
- Modify: src/ui/pages/operator/include/shekinah/ui/operator_page.hpp and create src/ui/pages/operator/operator_page_playlists.cpp for playlist projection/handler forwarding.
- Modify: src/ui/CMakeLists.txt to compile the new UI files.

### Tests and documentation

- Add domain/application tests under tests/domain and tests/application.
- Add storage tests under tests/storage.
- Add UI tests under tests/ui and the end-to-end flow under tests/e2e.
- Add the no-media playlist workload under tests/performance.
- Modify tests/CMakeLists.txt for all new sources and target links.
- Modify README.md and docs/development.md to document playlist behavior and low-end verification.
- Modify tools/n4000_bench/main.cpp only after the core feature and performance test are green, adding a bounded metadata-only playlist workload report.

## Execution protocol

For every task below:

1. Write the named failing test first.
2. Run the exact focused command and record the first failure.
3. Implement only the stated production change.
4. Run the exact focused command again and then the stated debug/release target gate.
5. Run git diff --check, inspect the staged scope, and create the listed commit.

Targeted commands use these forms:

`powershell
cmake --build --preset windows-ucrt64-debug --target <target> --parallel 2
ctest --test-dir build/windows-ucrt64-debug -R <test-regex> --output-on-failure
cmake --build --preset windows-ucrt64-release --target <target> --parallel 2
ctest --test-dir build/windows-ucrt64-release -R <test-regex> --output-on-failure
`

If a CMake source list changes, re-run the matching configure preset before building:

`powershell
cmake --preset windows-ucrt64-debug
cmake --preset windows-ucrt64-release
`

---

### Task 1: Characterize the current selection/live boundary

**Files:**
- Modify: tests/application/presentation_service_test.cpp
- Modify: tests/ui/project_session_order_test.cpp

**Interfaces:**
- Consumes: existing PresentationService::select_service_item, take_live, and ServiceOrderRefreshCoordinator::refresh.
- Produces: regression coverage proving item selection is not live and identifying the current project-open reset behavior before playlist refresh modes are introduced.

- [ ] **Step 1: Write the failing/characterization tests.** Add a test named selecting a playlist item preserves the current Program that registers two items, takes the first cue live, selects the second item, and asserts program() is unchanged. Add a test named project-open service-order refresh resets the presentation session that calls the existing refresh path and asserts the clear state.
- [ ] **Step 2: Run the characterization tests.** Run ctest --test-dir build/windows-ucrt64-debug -R "shekinah_application_tests|shekinah_ui_tests" --output-on-failure. Expected: the selection test passes; the refresh test records the current reset contract.
- [ ] **Step 3: Keep production unchanged.** Do not add a workaround in this task; the tests establish the boundary that later playlist refresh work must preserve.
- [ ] **Step 4: Run both target gates.** Run the same application/UI CTest regex in release after building both targets.
- [ ] **Step 5: Commit.** git add tests/application/presentation_service_test.cpp tests/ui/project_session_order_test.cpp; git commit -m "test: characterize playlist selection safety"

### Task 2: Add playlist-oriented domain names with compatibility aliases

**Files:**
- Modify: src/core/domain/include/shekinah/domain/model.hpp
- Create: tests/domain/playlist_model_test.cpp
- Modify: tests/CMakeLists.txt

**Interfaces:**
- Produces: domain::PlaylistId, domain::PlaylistItemId, domain::Playlist, domain::PlaylistItem, domain::PlaylistId == domain::ServiceOrderId, and domain::PlaylistItem == domain::ServiceOrderItem compatibility aliases.

- [ ] **Step 1: Write the failing model test.** Add playlist metadata preserves id and title constructing Playlist{PlaylistId{"playlist-1"}, "Sunday Morning"} and asserting both fields and equality. Add service-order aliases remain source-compatible using ServiceOrderId and ServiceOrderItem in the existing aggregate shape.
- [ ] **Step 2: Run the domain target.** Run cmake --build --preset windows-ucrt64-debug --target shekinah_domain_tests --parallel 2; expected: the new test does not compile because playlist types do not exist.
- [ ] **Step 3: Implement the aliases and metadata record.** In model.hpp, define PlaylistTag, PlaylistItemTag, PlaylistId, PlaylistItemId, Playlist, and aliases from the existing service-order names without changing field layout or constructors used by current tests.
- [ ] **Step 4: Verify debug and release.** Run ctest --test-dir build/windows-ucrt64-debug -R shekinah_domain_tests --output-on-failure and the equivalent release command; expected: all existing and new domain tests pass.
- [ ] **Step 5: Commit.** git add src/core/domain/include/shekinah/domain/model.hpp tests/domain/playlist_model_test.cpp tests/CMakeLists.txt; git commit -m "domain: add playlist metadata contracts"

### Task 3: Add strict playlist-name normalization policy

**Files:**
- Create: src/core/application/include/shekinah/application/playlist_name_policy.hpp
- Create: src/core/application/playlist_name_policy.cpp
- Create: tests/application/playlist_name_policy_test.cpp
- Modify: src/core/application/CMakeLists.txt
- Modify: tests/CMakeLists.txt

**Interfaces:**
- Produces: application::normalize_playlist_title(std::string) returning Result<std::string> and application::playlist_title_available(const std::vector<domain::Playlist>&, std::string_view, std::optional<domain::PlaylistId>) returning Status.

- [ ] **Step 1: Write the failing policy tests.** Cover trimming "  Sunday  " to "Sunday", blank input failure, case-insensitive duplicate failure for "sUnDaY", and rename self-exclusion by passing the existing ID in the optional argument.
- [ ] **Step 2: Run the application target.** Build shekinah_application_tests; expected: compilation fails because the policy header/functions are absent.
- [ ] **Step 3: Implement the minimal pure policy.** Use std::string trimming with std::isspace, compare titles with ASCII case-folding via std::tolower, and return ErrorCode::invalid_input with stable messages for blank and duplicate names.
- [ ] **Step 4: Verify both configurations.** Run ctest --test-dir build/windows-ucrt64-debug -R shekinah_application_tests --output-on-failure and release; expected: all policy tests pass within the existing application lane.
- [ ] **Step 5: Commit.** git add src/core/application/include/shekinah/application/playlist_name_policy.hpp src/core/application/playlist_name_policy.cpp tests/application/playlist_name_policy_test.cpp src/core/application/CMakeLists.txt tests/CMakeLists.txt; git commit -m "application: enforce playlist name policy"

### Task 4: Add active-playlist deletion fallback policy

**Files:**
- Create: src/core/application/include/shekinah/application/playlist_selection_policy.hpp
- Create: src/core/application/playlist_selection_policy.cpp
- Create: tests/application/playlist_selection_policy_test.cpp
- Modify: src/core/application/CMakeLists.txt
- Modify: tests/CMakeLists.txt

**Interfaces:**
- Produces: application::choose_playlist_after_delete(const std::vector<domain::Playlist>&, const domain::PlaylistId&) returning Result<domain::PlaylistId>.

- [ ] **Step 1: Write the failing policy tests.** Cover final-playlist failure, choosing the preceding playlist when deleting the middle item, choosing the first remaining playlist when deleting the first item, and rejecting an unknown deleted ID.
- [ ] **Step 2: Run the focused application test.** Run shekinah_application_tests; expected: the new policy symbols are missing.
- [ ] **Step 3: Implement deterministic fallback.** Locate the deleted ID in the stable list, reject lists with fewer than two entries, return the previous index when available, otherwise return index zero.
- [ ] **Step 4: Verify debug/release application tests.** Expected: all playlist policy and existing application tests pass.
- [ ] **Step 5: Commit.** git add src/core/application/include/shekinah/application/playlist_selection_policy.hpp src/core/application/playlist_selection_policy.cpp tests/application/playlist_selection_policy_test.cpp src/core/application/CMakeLists.txt tests/CMakeLists.txt; git commit -m "application: define playlist deletion fallback"

### Task 5: Define the typed playlist repository contract

**Files:**
- Create: src/storage/sqlite/include/shekinah/storage/playlist_repository.hpp
- Create: tests/storage/playlist_repository_contract_test.cpp
- Modify: tests/CMakeLists.txt

**Interfaces:**
- Produces: storage::PlaylistRepository with list_playlists, ensure_playlist, create_playlist, rename_playlist, delete_playlist, append_to_playlist, remove_from_playlist, move_in_playlist, and load_playlist pure virtual methods using domain::Playlist and domain::PlaylistItem.

- [ ] **Step 1: Write a compile-level fake test.** Define FakePlaylistRepository in the test implementing every declared method and assert a fake playlist can be returned from list_playlists.
- [ ] **Step 2: Run the storage target.** Expected: the repository header is missing and the fake cannot compile.
- [ ] **Step 3: Add the exact interface.** Include domain model/result headers, std::string, std::vector, and std::cstdint; keep the interface independent of Qt and sqlite3.h.
- [ ] **Step 4: Verify both storage test binaries.** Build/run shekinah_storage_tests in debug and release; expected: the contract test passes and no existing storage behavior changes.
- [ ] **Step 5: Commit.** git add src/storage/sqlite/include/shekinah/storage/playlist_repository.hpp tests/storage/playlist_repository_contract_test.cpp tests/CMakeLists.txt; git commit -m "storage: define playlist repository contract"

### Task 6: Implement SQLite playlist listing and default initialization

**Files:**
- Create: src/storage/sqlite/internal/sqlite_playlist_repository.hpp
- Create: src/storage/sqlite/playlist_repository_catalog.cpp
- Create: src/storage/sqlite/playlist_repository_mutations.cpp
- Create: src/storage/sqlite/playlist_repository_items.cpp
- Modify: src/storage/sqlite/CMakeLists.txt
- Create: tests/storage/playlist_repository_catalog_test.cpp
- Modify: tests/CMakeLists.txt

**Interfaces:**
- Produces: storage::SqlitePlaylistRepository(ProjectStore&) with a complete vtable; catalog methods are implemented directly and item methods initially delegate to the existing SqliteServiceOrderRepository until Task 9 replaces that delegation with playlist-owned SQL.

- [ ] **Step 1: Write failing SQLite tests.** Open a temporary project, call ensure_playlist(PlaylistId{"default-service"}, "Service Order"), assert one record is listed in deterministic created_at,id order, then call ensure again with a renamed title and assert the same ID is updated rather than duplicated.
- [ ] **Step 2: Run the new storage test.** Expected: SqlitePlaylistRepository is missing.
- [ ] **Step 3: Implement catalog SQL and link-complete item delegation.** Use SELECT id,title FROM service_orders ORDER BY created_at ASC,id ASC, validate IDs/titles before writes, and use the existing ProjectStore::transaction plus sqlite_internal::Statement helpers. Define the item virtuals in playlist_repository_items.cpp by delegating to a private SqliteServiceOrderRepository member so the adapter can be instantiated before direct playlist item SQL is introduced.
- [ ] **Step 4: Verify debug/release storage gates.** Expected: catalog tests and all existing storage tests pass.
- [ ] **Step 5: Commit.** git add src/storage/sqlite/internal/sqlite_playlist_repository.hpp src/storage/sqlite/playlist_repository_catalog.cpp src/storage/sqlite/CMakeLists.txt tests/storage/playlist_repository_catalog_test.cpp tests/CMakeLists.txt; git commit -m "storage: list and initialize playlists"

### Task 7: Implement SQLite playlist creation and rename validation

**Files:**
- Modify: src/storage/sqlite/internal/sqlite_playlist_repository.hpp
- Modify: src/storage/sqlite/playlist_repository_catalog.cpp
- Create: src/storage/sqlite/playlist_repository_mutations.cpp
- Modify: src/storage/sqlite/CMakeLists.txt
- Modify: tests/storage/playlist_repository_catalog_test.cpp

**Interfaces:**
- Produces: create_playlist(const PlaylistId&, std::string) and rename_playlist(const PlaylistId&, std::string) with atomic case-insensitive title checks.

- [ ] **Step 1: Write failing storage tests.** Assert creation returns a blank playlist, rejects a duplicate ID, rejects a blank title, rejects a case-insensitive title collision, and permits renaming a playlist to its own current title.
- [ ] **Step 2: Run the focused storage binary.** Expected: the new methods are absent or return the old unsupported behavior.
- [ ] **Step 3: Implement atomic validation.** In each transaction, run SELECT 1 FROM service_orders WHERE lower(title)=lower(?1) AND id<>?2 LIMIT 1, then insert/update only after the lookup is clear. Return invalid_input for title conflicts and not_found for unknown IDs.
- [ ] **Step 4: Verify both storage configurations.** Expected: create/rename tests pass and legacy order tests remain green.
- [ ] **Step 5: Commit.** git add src/storage/sqlite/internal/sqlite_playlist_repository.hpp src/storage/sqlite/playlist_repository_catalog.cpp src/storage/sqlite/playlist_repository_mutations.cpp src/storage/sqlite/CMakeLists.txt tests/storage/playlist_repository_catalog_test.cpp; git commit -m "storage: create and rename playlists"

### Task 8: Implement SQLite playlist deletion and item cascade behavior

**Files:**
- Modify: src/storage/sqlite/internal/sqlite_playlist_repository.hpp
- Modify: src/storage/sqlite/playlist_repository_mutations.cpp
- Modify: tests/storage/playlist_repository_catalog_test.cpp

**Interfaces:**
- Produces: delete_playlist(const PlaylistId&) that deletes only the playlist row and its foreign-key-cascaded item references.

- [ ] **Step 1: Write failing deletion tests.** Create a playlist, append a Song reference through the existing service-order repository fixture, delete the playlist, assert its items disappear, and assert the Song remains loadable. Also assert unknown playlist deletion returns not_found.
- [ ] **Step 2: Run the focused storage test.** Expected: deletion is unimplemented.
- [ ] **Step 3: Implement one transactional delete.** Delete by ID, check sqlite3_changes, and rely on the already-enabled PRAGMA foreign_keys = ON for item cascade; do not delete content tables.
- [ ] **Step 4: Verify debug/release storage gates.** Expected: cascade and reusable-content assertions pass.
- [ ] **Step 5: Commit.** git add src/storage/sqlite/internal/sqlite_playlist_repository.hpp src/storage/sqlite/playlist_repository_mutations.cpp tests/storage/playlist_repository_catalog_test.cpp; git commit -m "storage: delete playlists without deleting content"

### Task 9: Implement SQLite playlist-scoped item operations

**Files:**
- Create: src/storage/sqlite/playlist_repository_items.cpp
- Modify: src/storage/sqlite/internal/sqlite_playlist_repository.hpp
- Modify: tests/storage/playlist_repository_catalog_test.cpp

**Interfaces:**
- Produces: playlist-scoped append/load/remove/move operations matching the existing service-order ordinal behavior.

- [ ] **Step 1: Write failing item tests.** Cover repeated references, ordered load, remove by item ID, move with ordinal repair, unknown playlist rejection, and missing content rejection.
- [ ] **Step 2: Run the focused storage target.** Expected: item methods are missing.
- [ ] **Step 3: Implement SQL by adapting the existing service-order repository queries.** Keep service_order_items as the physical table, validate the owning playlist, use content_exists, and preserve ordinal ASC,id ASC ordering.
- [ ] **Step 4: Verify both storage gates.** Expected: all new item tests plus existing content-repository tests pass.
- [ ] **Step 5: Commit.** git add src/storage/sqlite/playlist_repository_items.cpp src/storage/sqlite/internal/sqlite_playlist_repository.hpp tests/storage/playlist_repository_catalog_test.cpp; git commit -m "storage: support playlist item mutations"

### Task 10: Expose playlist catalog and item loading through ProjectSession

**Files:**
- Modify: src/storage/sqlite/include/shekinah/storage/project_session.hpp
- Modify: src/storage/sqlite/project_session.cpp
- Create: tests/storage/project_session_playlist_test.cpp
- Modify: tests/CMakeLists.txt

**Interfaces:**
- Produces: ProjectSession::list_playlists, ensure_playlist, create_playlist, rename_playlist, delete_playlist, append_to_playlist, remove_playlist_item, move_playlist_item, and load_playlist.

- [ ] **Step 1: Write failing session tests.** Assert all new methods reject an unopened session with storage_failure, and an opened temporary project can create/list/load a blank playlist.
- [ ] **Step 2: Run shekinah_storage_tests.** Expected: methods are absent from ProjectSession.
- [ ] **Step 3: Add the std::unique_ptr<PlaylistRepository> playlists_ member and delegate methods.** Instantiate SqlitePlaylistRepository during open, reset it before store_ during close, and preserve the existing service-order repository member for compatibility during migration.
- [ ] **Step 4: Verify debug/release storage targets.** Expected: new session tests and all old session tests pass.
- [ ] **Step 5: Commit.** git add src/storage/sqlite/include/shekinah/storage/project_session.hpp src/storage/sqlite/project_session.cpp tests/storage/project_session_playlist_test.cpp tests/CMakeLists.txt; git commit -m "storage: expose playlists through project sessions"

### Task 11: Preserve legacy service-order session behavior over the playlist store

**Files:**
- Modify: src/storage/sqlite/project_session.cpp
- Modify: src/storage/sqlite/include/shekinah/storage/project_session.hpp
- Modify: tests/storage/project_session_playlist_test.cpp

**Interfaces:**
- Produces: existing ensure_service_order, append_to_service_order, remove_service_order_item, move_service_order_item, and load_service_order wrappers delegating to the playlist repository while old callers remain source-compatible.

- [ ] **Step 1: Write failing compatibility test.** Create a playlist through the new API, append/load/move/remove through the old service-order session methods, and assert the same rows are observed from both APIs.
- [ ] **Step 2: Run the focused storage test.** Expected: old and new session boundaries use separate repository state or return inconsistent data.
- [ ] **Step 3: Delegate old methods to playlists_.** Keep error messages compatible with existing tests and remove duplicate mutation ownership from service_orders_ only after all old wrappers call the new repository.
- [ ] **Step 4: Verify storage and UI session tests in both configs.** Expected: no existing service-order persistence regression.
- [ ] **Step 5: Commit.** git add src/storage/sqlite/project_session.cpp src/storage/sqlite/include/shekinah/storage/project_session.hpp tests/storage/project_session_playlist_test.cpp; git commit -m "storage: preserve service-order compatibility through playlists"

### Task 12: Add PlaylistCoordinator catalog and active-selection state

**Files:**
- Create: src/ui/app/playlist_coordinator.hpp
- Create: src/ui/app/playlist_coordinator.cpp
- Create: tests/ui/playlist_coordinator_test.cpp
- Modify: src/ui/CMakeLists.txt
- Modify: tests/CMakeLists.txt

**Interfaces:**
- Produces: PlaylistCoordinator(ProjectSession&), ensure_default_playlist, list, active, activate(PlaylistId), and load_active.

- [ ] **Step 1: Write failing coordinator tests.** Open a temporary project, ensure the default playlist, assert the active ID is default-service, activate a second listed playlist, and reject an unknown ID without changing active().
- [ ] **Step 2: Build the UI test target.** Expected: PlaylistCoordinator is absent.
- [ ] **Step 3: Implement catalog state only.** Store std::optional<PlaylistId> active_; activate must verify the ID exists from session_.list_playlists() before changing it.
- [ ] **Step 4: Verify debug/release UI targets.** Expected: coordinator tests pass without constructing the main window.
- [ ] **Step 5: Commit.** git add src/ui/app/playlist_coordinator.hpp src/ui/app/playlist_coordinator.cpp src/ui/CMakeLists.txt tests/ui/playlist_coordinator_test.cpp tests/CMakeLists.txt; git commit -m "ui: add active playlist coordinator"

### Task 13: Add deterministic playlist ID allocation and blank creation

**Files:**
- Modify: src/ui/app/playlist_coordinator.hpp
- Modify: src/ui/app/playlist_coordinator.cpp
- Modify: tests/ui/playlist_coordinator_test.cpp

**Interfaces:**
- Produces: PlaylistCoordinator::create(std::string title) returning Result<PlaylistId> and generating the first unused playlist-N ID.

- [ ] **Step 1: Write failing creation tests.** Assert creation trims the title, inserts no items, activates the returned ID, and chooses playlist-1, then playlist-2 when the first exists.
- [ ] **Step 2: Run the focused UI test.** Expected: create is absent.
- [ ] **Step 3: Implement ID allocation and creation.** List existing playlists, increment a local integer until playlist-N is unused, call session_.create_playlist, then call activate and return the ID.
- [ ] **Step 4: Verify debug/release UI tests.** Expected: creation tests pass and the project remains reopenable.
- [ ] **Step 5: Commit.** git add src/ui/app/playlist_coordinator.hpp src/ui/app/playlist_coordinator.cpp tests/ui/playlist_coordinator_test.cpp; git commit -m "ui: create blank playlists"

### Task 14: Add coordinator rename behavior

**Files:**
- Modify: src/ui/app/playlist_coordinator.hpp
- Modify: src/ui/app/playlist_coordinator.cpp
- Modify: tests/ui/playlist_coordinator_test.cpp

**Interfaces:**
- Produces: PlaylistCoordinator::rename(PlaylistId, std::string) and validate_new_title/validate_rename_title methods returning Status for dialog validation.

- [ ] **Step 1: Write failing rename tests.** Cover successful active rename, blank/duplicate rejection, self-title acceptance, and preservation of the active ID after rename.
- [ ] **Step 2: Run the coordinator test.** Expected: rename/validation methods are missing.
- [ ] **Step 3: Implement validation delegation and storage rename.** Load the catalog, invoke the application name policy, and call ProjectSession::rename_playlist only after policy success.
- [ ] **Step 4: Verify both UI configurations.** Expected: all coordinator CRUD tests pass.
- [ ] **Step 5: Commit.** git add src/ui/app/playlist_coordinator.hpp src/ui/app/playlist_coordinator.cpp tests/ui/playlist_coordinator_test.cpp; git commit -m "ui: rename playlists through coordinator"

### Task 15: Add coordinator deletion guard and fallback activation

**Files:**
- Modify: src/ui/app/playlist_coordinator.hpp
- Modify: src/ui/app/playlist_coordinator.cpp
- Modify: tests/ui/playlist_coordinator_test.cpp

**Interfaces:**
- Produces: PlaylistCoordinator::delete_playlist(PlaylistId) returning Result<PlaylistId> with the newly active fallback ID; final-playlist deletion fails.

- [ ] **Step 1: Write failing deletion tests.** Cover final deletion failure with unchanged active ID, active-middle deletion selecting the previous playlist, active-first deletion selecting the first remaining playlist, and non-active deletion preserving active ID.
- [ ] **Step 2: Run the focused coordinator target.** Expected: deletion method is absent.
- [ ] **Step 3: Implement list-before-delete, policy selection, delete, and activate.** Do not call delete when the catalog has one entry; do not update active_ until storage deletion succeeds.
- [ ] **Step 4: Verify debug/release UI tests.** Expected: fallback and failure tests pass.
- [ ] **Step 5: Commit.** git add src/ui/app/playlist_coordinator.hpp src/ui/app/playlist_coordinator.cpp tests/ui/playlist_coordinator_test.cpp; git commit -m "ui: guard playlist deletion and choose fallback"

### Task 16: Route playlist item mutations through the active coordinator

**Files:**
- Modify: src/ui/app/playlist_coordinator.hpp
- Modify: src/ui/app/playlist_coordinator.cpp
- Modify: tests/ui/playlist_coordinator_test.cpp

**Interfaces:**
- Produces: append(ContentRef), remove(PlaylistItemId), move(PlaylistItemId, int64_t), and load_active() operating against active_ instead of default-service.

- [ ] **Step 1: Write failing tests.** Create two playlists, activate the second, append/move/remove an item, and assert the first remains empty while the second changes.
- [ ] **Step 2: Run the coordinator test.** Expected: item methods are not active-playlist scoped.
- [ ] **Step 3: Implement active-ID checks and delegation.** Return invalid_input when no active playlist exists; pass the active ID to ProjectSession for every mutation/load.
- [ ] **Step 4: Verify debug/release UI tests.** Expected: active playlist isolation passes.
- [ ] **Step 5: Commit.** git add src/ui/app/playlist_coordinator.hpp src/ui/app/playlist_coordinator.cpp tests/ui/playlist_coordinator_test.cpp; git commit -m "ui: scope playlist items to the active playlist"

### Task 17: Compose PlaylistCoordinator in project services

**Files:**
- Modify: src/ui/app/project_operations_services.hpp
- Modify: src/ui/app/project_operations_services.cpp
- Modify: src/ui/app/project_feature_services.hpp
- Modify: src/ui/app/project_feature_services.cpp
- Modify: src/ui/CMakeLists.txt
- Modify: tests/ui/playlist_coordinator_test.cpp

**Interfaces:**
- Produces: ProjectOperationsServices::playlists() returning PlaylistCoordinator& while retaining service_order() only until all call sites are migrated.

- [ ] **Step 1: Write a failing composition test.** Construct ProjectFeatureServices with a presentation service and assert operations().playlists() is available after opening a project.
- [ ] **Step 2: Run the UI test target.** Expected: the new accessor and constructor wiring are absent.
- [ ] **Step 3: Add the owned coordinator and accessor.** Construct it before lifecycle services, pass it to the lifecycle coordinator, and keep the old service-order coordinator alive only for unchanged compilation paths.
- [ ] **Step 4: Verify both UI configurations.** Expected: composition and existing main-window tests pass.
- [ ] **Step 5: Commit.** git add src/ui/app/project_operations_services.hpp src/ui/app/project_operations_services.cpp src/ui/app/project_feature_services.hpp src/ui/app/project_feature_services.cpp src/ui/CMakeLists.txt tests/ui/playlist_coordinator_test.cpp; git commit -m "ui: compose playlist services"

### Task 18: Initialize the default playlist during project lifecycle

**Files:**
- Modify: src/ui/app/project_lifecycle_coordinator.hpp
- Modify: src/ui/app/project_lifecycle_coordinator.cpp
- Modify: tests/ui/project_session_test.cpp

**Interfaces:**
- Produces: lifecycle open behavior that calls PlaylistCoordinator::ensure_default_playlist, resets active state only after successful open, and keeps content ID reset behavior unchanged.

- [ ] **Step 1: Write the failing lifecycle test.** Open a fresh project through ProjectLifecycleCoordinator, assert the default playlist exists and is active, then close and assert the session is closed.
- [ ] **Step 2: Run the focused UI test.** Expected: lifecycle still initializes only the old service-order coordinator.
- [ ] **Step 3: Replace the lifecycle dependency with PlaylistCoordinator&.** Keep PresentationService::reset() on close and preserve failed-open cleanup.
- [ ] **Step 4: Verify debug/release UI tests.** Expected: lifecycle and existing content-ID tests pass.
- [ ] **Step 5: Commit.** git add src/ui/app/project_lifecycle_coordinator.hpp src/ui/app/project_lifecycle_coordinator.cpp tests/ui/project_session_test.cpp; git commit -m "ui: initialize playlists with project lifecycle"

### Task 19: Add playlist refresh modes that preserve Program when required

**Files:**
- Create: src/ui/app/playlist_refresh_coordinator.hpp
- Create: src/ui/app/playlist_refresh_coordinator.cpp
- Create: tests/ui/playlist_refresh_coordinator_test.cpp
- Modify: src/ui/CMakeLists.txt
- Modify: tests/CMakeLists.txt

**Interfaces:**
- Produces: enum class PlaylistRefreshMode { project_open, preserve_program }, PlaylistRefreshProjection { vector<Playlist> playlists; optional<PlaylistId> active_playlist; vector<ServiceOrderView> views; bool select_first; }, and PlaylistRefreshCoordinator::refresh(PlaylistRefreshMode).

- [ ] **Step 1: Write failing refresh tests.** Assert project_open resets the presentation and selects the first item, while preserve_program leaves a previously live ProgramState unchanged and sets select_first=false.
- [ ] **Step 2: Run the new UI test.** Expected: the new coordinator/projection types are missing.
- [ ] **Step 3: Implement refresh.** List playlists, load active items, build existing ServiceOrderView rows, call presentation_.reset() only for project_open, and always call presentation_.set_service_order after loading.
- [ ] **Step 4: Verify debug/release UI tests.** Expected: both refresh modes and old view projection tests pass.
- [ ] **Step 5: Commit.** git add src/ui/app/playlist_refresh_coordinator.hpp src/ui/app/playlist_refresh_coordinator.cpp src/ui/CMakeLists.txt tests/ui/playlist_refresh_coordinator_test.cpp tests/CMakeLists.txt; git commit -m "ui: separate playlist refresh from live program reset"

### Task 20: Replace operator refresh composition with PlaylistRefreshCoordinator

**Files:**
- Modify: src/ui/app/operator_feature_services.hpp
- Modify: src/ui/app/operator_feature_services.cpp
- Modify: src/ui/app/main_window_service_order_refresh.cpp
- Modify: src/ui/app/main_window_projects.cpp
- Modify: src/ui/app/include/shekinah/ui/main_window.hpp
- Modify: src/ui/CMakeLists.txt

**Interfaces:**
- Produces: OperatorFeatureServices::playlist_refresh() and ShekinahWindow::refresh_playlist(PlaylistRefreshMode); the old refresh_service_order() becomes a compatibility wrapper that uses preserve_program for non-open refreshes, while open_project() explicitly uses project_open.

- [ ] **Step 1: Write the failing integration test.** Add a main-window test that takes a cue live, invokes the non-open playlist refresh path, and asserts Program remains cue/live.
- [ ] **Step 2: Run the UI target.** Expected: the new service accessor/method is absent and the current refresh resets Program.
- [ ] **Step 3: Inject PlaylistCoordinator and PlaylistRefreshCoordinator.** Update construction order, make refresh_service_order() delegate to refresh_playlist(PlaylistRefreshMode::preserve_program), and make open_project() call refresh_playlist(PlaylistRefreshMode::project_open).
- [ ] **Step 4: Verify debug/release UI tests.** Expected: current item mutation tests still pass and the live-preservation test passes.
- [ ] **Step 5: Commit.** git add src/ui/app/operator_feature_services.hpp src/ui/app/operator_feature_services.cpp src/ui/app/main_window_service_order_refresh.cpp src/ui/app/include/shekinah/ui/main_window.hpp src/ui/CMakeLists.txt; git commit -m "ui: compose playlist refresh services"

### Task 21: Project playlist projections through OperatorPage

**Files:**
- Modify: src/ui/app/operator_page_projection_coordinator.hpp
- Modify: src/ui/app/operator_page_projection_coordinator.cpp
- Modify: src/ui/pages/operator/include/shekinah/ui/operator_page.hpp
- Create: src/ui/pages/operator/operator_page_playlists.cpp
- Modify: src/ui/CMakeLists.txt
- Create: tests/ui/operator_page_playlist_projection_test.cpp
- Modify: tests/CMakeLists.txt

**Interfaces:**
- Produces: OperatorPage::set_playlists, set_active_playlist, set_playlist_selection_handler, set_new_playlist_handler, set_rename_playlist_handler, and set_delete_playlist_handler; OperatorPageProjectionCoordinator::apply_playlist(PlaylistRefreshProjection).

- [ ] **Step 1: Write failing projection tests.** Apply a projection with two playlist records and two item views; assert the widget receives both playlist names, active ID, and items. Apply an empty projection and assert cues/title clear.
- [ ] **Step 2: Run shekinah_ui_tests.** Expected: playlist forwarding methods are missing.
- [ ] **Step 3: Implement forwarding only.** Keep existing service-order item methods and add playlist methods in a focused binding source; apply_playlist must not call any Program mutation.
- [ ] **Step 4: Verify debug/release UI tests.** Expected: projection tests and existing operator-page tests pass.
- [ ] **Step 5: Commit.** git add src/ui/app/operator_page_projection_coordinator.hpp src/ui/app/operator_page_projection_coordinator.cpp src/ui/pages/operator/include/shekinah/ui/operator_page.hpp src/ui/pages/operator/operator_page_playlists.cpp src/ui/CMakeLists.txt tests/ui/operator_page_playlist_projection_test.cpp tests/CMakeLists.txt; git commit -m "ui: project playlist catalog to operator page"

### Task 22: Add playlist state storage to ServiceOrderWidget

**Files:**
- Modify: src/ui/widgets/service_order/include/shekinah/ui/service_order_widget.hpp
- Create: src/ui/widgets/service_order/service_order_playlists.cpp
- Modify: src/ui/CMakeLists.txt
- Modify: tests/ui/service_order_widget_test.cpp

**Interfaces:**
- Produces: ServiceOrderWidget::set_playlists(std::vector<domain::Playlist>), set_active_playlist(std::optional<domain::PlaylistId>), playlists(), and stable playlist state fields without changing item drag/drop behavior.

- [ ] **Step 1: Write failing widget tests.** Set two playlists and an active ID; assert the public playlist state reports both records before visible controls are added.
- [ ] **Step 2: Run the focused UI test.** Expected: playlist methods/state do not exist.
- [ ] **Step 3: Add state and no-op projection methods.** Store playlists and active ID, expose const accessors, and do not create visible controls in this task so the following task owns layout behavior.
- [ ] **Step 4: Verify debug/release UI tests.** Expected: all existing item tests remain green.
- [ ] **Step 5: Commit.** git add src/ui/widgets/service_order/include/shekinah/ui/service_order_widget.hpp src/ui/widgets/service_order/service_order_playlists.cpp src/ui/CMakeLists.txt tests/ui/service_order_widget_test.cpp; git commit -m "ui: add playlist state to service order workspace"

### Task 23: Add visible playlist selector and action controls

**Files:**
- Modify: src/ui/widgets/service_order/include/shekinah/ui/service_order_widget.hpp
- Modify: src/ui/widgets/service_order/service_order_constructor.cpp
- Modify: src/ui/widgets/service_order/service_order_header.cpp
- Create: src/ui/widgets/service_order/service_order_playlist_controls.cpp
- Modify: src/ui/CMakeLists.txt
- Modify: tests/ui/service_order_widget_test.cpp

**Interfaces:**
- Produces: visible QComboBox object name playlist-selector, QPushButton names playlist-new, playlist-rename, playlist-delete, and playlist selector signals/handlers.

- [ ] **Step 1: Write failing widget tests.** Assert the selector lists the supplied names, active selection matches the supplied ID, buttons have accessible names, and delete is disabled for one playlist.
- [ ] **Step 2: Run the focused UI binary.** Expected: child widgets and object names are absent.
- [ ] **Step 3: Implement the compact playlist toolbar.** Add a dedicated 30-32 px toolbar above the existing service-order header so the existing item-add control remains available; populate combo item data with playlist IDs and use QSignalBlocker during projection.
- [ ] **Step 4: Verify debug/release UI tests.** Expected: controls render and all existing service-order item tests still pass.
- [ ] **Step 5: Commit.** git add src/ui/widgets/service_order/include/shekinah/ui/service_order_widget.hpp src/ui/widgets/service_order/service_order_constructor.cpp src/ui/widgets/service_order/service_order_header.cpp src/ui/widgets/service_order/service_order_playlist_controls.cpp src/ui/CMakeLists.txt tests/ui/service_order_widget_test.cpp; git commit -m "ui: add accessible playlist controls"

### Task 24: Add the accessible playlist-name dialog

**Files:**
- Create: src/ui/features/manage_playlist/include/shekinah/ui/playlist_name_dialog.hpp
- Create: src/ui/features/manage_playlist/playlist_name_dialog.cpp
- Modify: src/ui/CMakeLists.txt
- Create: tests/ui/playlist_name_dialog_test.cpp
- Modify: tests/CMakeLists.txt

**Interfaces:**
- Produces: PlaylistNameDialog, set_title(QString), title(), set_validator(std::function<std::optional<QString>(QString)>), and QDialogButtonBox object name playlist-name-buttons.

- [ ] **Step 1: Write failing dialog tests.** Verify the name field receives focus, an empty title keeps the dialog open with visible error text, a validator-provided duplicate message keeps it open, and a valid name accepts.
- [ ] **Step 2: Run shekinah_ui_tests.** Expected: dialog class is absent.
- [ ] **Step 3: Implement the dialog.** Use a labelled QLineEdit, an error QLabel, and QDialogButtonBox; connect accepted to validator execution, keeping the dialog open on std::optional<QString> error.
- [ ] **Step 4: Verify debug/release UI tests.** Expected: dialog tests pass in the Qt test lane.
- [ ] **Step 5: Commit.** git add src/ui/features/manage_playlist/include/shekinah/ui/playlist_name_dialog.hpp src/ui/features/manage_playlist/playlist_name_dialog.cpp src/ui/CMakeLists.txt tests/ui/playlist_name_dialog_test.cpp tests/CMakeLists.txt; git commit -m "ui: add validated playlist name dialog"

### Task 25: Emit playlist actions from ServiceOrderWidget

**Files:**
- Modify: src/ui/widgets/service_order/include/shekinah/ui/service_order_widget.hpp
- Modify: src/ui/widgets/service_order/service_order_playlist_controls.cpp
- Modify: src/ui/widgets/service_order/service_order_actions.cpp
- Modify: tests/ui/service_order_widget_test.cpp

**Interfaces:**
- Produces: set_new_playlist_handler(std::function<void()>), set_playlist_selection_handler(std::function<void(PlaylistId)>), set_playlist_rename_handler(std::function<void(PlaylistId)>), and set_playlist_delete_handler(std::function<void(PlaylistId)>).

- [ ] **Step 1: Write failing interaction tests.** Click New and assert the callback, change combo index and assert the selected ID, click Rename/Delete and assert the active ID is passed.
- [ ] **Step 2: Run the focused widget tests.** Expected: handlers are absent or buttons have no callbacks.
- [ ] **Step 3: Connect controls with guarded signal handling.** New emits without an ID; selector emits the PlaylistId stored in item data; rename/delete emit the current active ID only when present.
- [ ] **Step 4: Verify debug/release UI tests.** Expected: action callbacks pass and existing filter/item controls remain green.
- [ ] **Step 5: Commit.** git add src/ui/widgets/service_order/include/shekinah/ui/service_order_widget.hpp src/ui/widgets/service_order/service_order_playlist_controls.cpp src/ui/widgets/service_order/service_order_actions.cpp tests/ui/service_order_widget_test.cpp; git commit -m "ui: wire playlist workspace actions"

### Task 26: Wire New and Rename through ShekinahWindow

**Files:**
- Modify: src/ui/app/include/shekinah/ui/main_window.hpp
- Create: src/ui/app/main_window_playlists.cpp
- Modify: src/ui/app/main_window_operator_feature_bindings.cpp
- Modify: src/ui/app/main_window_projects.cpp
- Modify: src/ui/CMakeLists.txt
- Modify: tests/ui/project_session_test.cpp

**Interfaces:**
- Produces: private ShekinahWindow::new_playlist, rename_playlist, switch_playlist, and refresh_playlist handlers plus visible create/rename behavior.

- [ ] **Step 1: Write failing main-window tests.** Open a project, click playlist-new, fill PlaylistNameDialog with Youth Service, save, and assert the selector contains/activates it. Then invoke rename and assert the title changes while the same ID remains active.
- [ ] **Step 2: Run the focused UI test.** Expected: buttons are not wired to the window and no dialog opens.
- [ ] **Step 3: Implement create/rename handlers.** Use PlaylistNameDialog validators backed by PlaylistCoordinator, call coordinator methods after acceptance, show recoverable QMessageBox errors, and call refresh_playlist(preserve_program) only after successful writes.
- [ ] **Step 4: Verify debug/release UI tests.** Expected: create/rename tests pass and Program remains unchanged.
- [ ] **Step 5: Commit.** git add src/ui/app/include/shekinah/ui/main_window.hpp src/ui/app/main_window_playlists.cpp src/ui/app/main_window_operator_feature_bindings.cpp src/ui/app/main_window_projects.cpp src/ui/CMakeLists.txt tests/ui/project_session_test.cpp; git commit -m "ui: create and rename playlists from operator workspace"

### Task 27: Wire Delete with confirmation and final-playlist protection

**Files:**
- Modify: src/ui/app/main_window_playlists.cpp
- Modify: src/ui/app/main_window_operator_feature_bindings.cpp
- Modify: tests/ui/project_session_test.cpp

**Interfaces:**
- Produces: delete action handling with QMessageBox::question, coordinator fallback activation, and disabled final-playlist UI state.

- [ ] **Step 1: Write failing UI tests.** Verify Delete is disabled with one playlist; create two playlists, schedule a test click on the confirmation's Yes button, delete the active playlist, and assert the remaining playlist becomes active and Program is unchanged.
- [ ] **Step 2: Run the focused UI test.** Expected: no delete confirmation/fallback behavior exists.
- [ ] **Step 3: Implement guarded delete.** Ask for confirmation using the playlist title, call delete_playlist, refresh with preserve_program, and surface coordinator errors without changing the selector.
- [ ] **Step 4: Verify debug/release UI tests.** Expected: deletion and final guard pass without modal-test hangs.
- [ ] **Step 5: Commit.** git add src/ui/app/main_window_playlists.cpp src/ui/app/main_window_operator_feature_bindings.cpp tests/ui/project_session_test.cpp; git commit -m "ui: safely delete playlists"

### Task 28: Wire playlist switching without changing Program

**Files:**
- Modify: src/ui/app/main_window_playlists.cpp
- Modify: src/ui/app/main_window_service_order_refresh.cpp
- Modify: src/ui/app/operator_page_projection_coordinator.cpp
- Modify: tests/ui/project_session_order_test.cpp

**Interfaces:**
- Produces: active combo switching that refreshes item metadata, clears cue selection, and preserves PresentationService::program().

- [ ] **Step 1: Write the failing switch test.** Create two playlists with different Songs, take a cue from playlist A live, switch the combo to playlist B, assert B's row is shown, cue grid selection is cleared, and Program still points to A's live cue.
- [ ] **Step 2: Run the focused UI/e2e test.** Expected: switching is not wired or the current reset path clears Program.
- [ ] **Step 3: Implement the switch handler.** Call PlaylistCoordinator::activate, then refresh_playlist(preserve_program); make projection updates block combo signals and avoid select_row(0) for preserve mode.
- [ ] **Step 4: Verify debug/release UI and e2e targets.** Expected: the live-preservation switch test passes.
- [ ] **Step 5: Commit.** git add src/ui/app/main_window_playlists.cpp src/ui/app/main_window_service_order_refresh.cpp src/ui/app/operator_page_projection_coordinator.cpp tests/ui/project_session_order_test.cpp; git commit -m "ui: switch playlists without disturbing live output"

### Task 29: Route operator item mutations to the active playlist

**Files:**
- Modify: src/ui/app/main_window_operator_bindings.cpp
- Modify: src/ui/app/main_window_operator_feature_bindings.cpp
- Modify: src/ui/app/main_window_library_bindings.cpp
- Modify: tests/ui/project_session_order_test.cpp

**Interfaces:**
- Produces: all existing item move/remove/content-drop paths call operations().playlists() and mutate the active playlist.

- [ ] **Step 1: Write failing multi-playlist mutation tests.** Create playlist A and B, activate B, add content through Library and drag/drop, move/remove an item, switch to A, and assert A has no item while B retains the expected order.
- [ ] **Step 2: Run the focused UI test.** Expected: handlers still call the hard-coded service-order coordinator and write to default-service.
- [ ] **Step 3: Replace call sites with PlaylistCoordinator.** Keep the existing item IDs/content references and refresh through preserve_program after successful mutations.
- [ ] **Step 4: Verify debug/release UI tests.** Expected: all service-order regression tests pass with active playlist routing.
- [ ] **Step 5: Commit.** git add src/ui/app/main_window_operator_bindings.cpp src/ui/app/main_window_operator_feature_bindings.cpp src/ui/app/main_window_library_bindings.cpp tests/ui/project_session_order_test.cpp; git commit -m "ui: route content mutations to active playlist"

### Task 30: Remove the hard-coded default-service runtime dependency

**Files:**
- Modify: src/ui/app/operator_feature_services.hpp
- Modify: src/ui/app/operator_feature_services.cpp
- Modify: src/ui/app/project_operations_services.hpp
- Modify: src/ui/app/project_operations_services.cpp
- Modify: src/ui/app/main_window.cpp
- Modify: src/ui/app/project_lifecycle_coordinator.cpp
- Modify: src/ui/CMakeLists.txt
- Modify: tests/ui/project_session_test.cpp

**Interfaces:**
- Produces: runtime composition that uses PlaylistCoordinator and PlaylistRefreshCoordinator directly; old ServiceOrderCoordinator is no longer constructed by the main window.

- [ ] **Step 1: Write the failing architecture/runtime test.** Open a project, create a playlist, close/reopen it, and assert the playlist list and item references survive without relying on ServiceOrderCoordinator.
- [ ] **Step 2: Run the UI target and architecture configure.** Expected: current constructors still require the old coordinator.
- [ ] **Step 3: Migrate construction and remove the runtime old coordinator.** Preserve compatibility wrapper methods only in storage where existing external tests need them; remove the UI ServiceOrderCoordinator dependency from operator/project feature services.
- [ ] **Step 4: Verify debug/release UI gates and shekinah_hotspots.** Expected: all UI tests pass and no source file exceeds the 500-LOC advisory threshold.
- [ ] **Step 5: Commit.** git add src/ui/app/operator_feature_services.hpp src/ui/app/operator_feature_services.cpp src/ui/app/project_operations_services.hpp src/ui/app/project_operations_services.cpp src/ui/app/main_window.cpp src/ui/app/project_lifecycle_coordinator.cpp src/ui/CMakeLists.txt tests/ui/project_session_test.cpp; git commit -m "refactor: remove hard-coded service-order runtime"

### Task 31: Add playlist context menu, keyboard access, and visible terminology

**Files:**
- Modify: src/ui/widgets/service_order/service_order_playlist_controls.cpp
- Modify: src/ui/widgets/service_order/service_order_header.cpp
- Modify: src/ui/widgets/service_order/service_order_theme.cpp
- Modify: src/ui/widgets/service_order/include/shekinah/ui/service_order_widget.hpp
- Modify: tests/ui/service_order_widget_test.cpp

**Interfaces:**
- Produces: context actions New Playlist, Rename Playlist, Delete Playlist; F2 rename; Delete delete; visible PLAYLIST terminology; and stable accessible names/tooltips.

- [ ] **Step 1: Write failing accessibility tests.** Assert the selector/buttons' accessible names, tooltips, tab focusability, F2 rename action, Delete action, and context-menu action labels.
- [ ] **Step 2: Run the widget test.** Expected: action names/shortcuts are missing.
- [ ] **Step 3: Implement keyboard/context handling.** Use QShortcut or the widget key event path already used by the service-order list; route actions through the same callbacks as visible buttons and preserve the final-playlist disabled state.
- [ ] **Step 4: Verify debug/release UI tests and hotspot report.** Expected: accessibility tests pass and no layout/theme regression appears.
- [ ] **Step 5: Commit.** git add src/ui/widgets/service_order/service_order_playlist_controls.cpp src/ui/widgets/service_order/service_order_header.cpp src/ui/widgets/service_order/service_order_theme.cpp src/ui/widgets/service_order/include/shekinah/ui/service_order_widget.hpp tests/ui/service_order_widget_test.cpp; git commit -m "ui: make playlist management discoverable and keyboard accessible"

### Task 32: Add the complete playlist management end-to-end flow

**Files:**
- Create: tests/e2e/playlist_management_test.cpp
- Modify: tests/CMakeLists.txt

**Interfaces:**
- Produces: one unfiltered e2e scenario covering create blank, add content, switch, item select, rename, delete active, final-playlist protection, reopen persistence, and live-output isolation.

- [ ] **Step 1: Write the failing e2e scenario.** Use TestProject, import two Song fixtures, create playlist A/B through the visible controls, populate each, take a cue from A live, switch/select B, rename B, delete B with an automated confirmation, and assert A remains active/live. Reopen the project and assert A/items persist.
- [ ] **Step 2: Run the e2e target.** Expected: one or more controls/wiring paths fail.
- [ ] **Step 3: Fix only production defects revealed by the scenario.** Keep the test assertions strict; do not add timing sleeps beyond existing QTest::qWait event-loop stabilization.
- [ ] **Step 4: Verify full debug/release e2e and UI labels.** Run ctest --test-dir build/windows-ucrt64-debug -L e2e --output-on-failure and release; expected: all e2e tests pass.
- [ ] **Step 5: Commit.** git add tests/e2e/playlist_management_test.cpp tests/CMakeLists.txt; git commit -m "test: cover playlist management end to end"

### Task 33: Add the metadata-only playlist performance lane

**Files:**
- Create: tests/performance/playlist_switch_performance_test.cpp
- Modify: tests/CMakeLists.txt

**Interfaces:**
- Produces: a performance test that creates 100 lightweight playlists and 500 ordered metadata references, repeatedly lists/loads playlist metadata, and proves no media repository/importer is involved.

- [ ] **Step 1: Write the failing performance test.** Use a temporary project and ProjectSession; create the workload, measure 50 catalog/load iterations with std::chrono::steady_clock, assert all results are correct, and assert the bounded test duration is below 5 seconds on the development machine.
- [ ] **Step 2: Run only the performance target.** Expected: the test target does not include the new source or storage linkage.
- [ ] **Step 3: Add the source and link shekinah_storage.** Keep the fixture media-free; do not assert a portable CPU percentage in CI.
- [ ] **Step 4: Verify debug/release performance lanes.** Run ctest --test-dir build/windows-ucrt64-debug -L performance --output-on-failure and release; expected: the lane stays below 110 seconds and the workload passes.
- [ ] **Step 5: Commit.** git add tests/performance/playlist_switch_performance_test.cpp tests/CMakeLists.txt; git commit -m "test: bound metadata-only playlist switching"

### Task 34: Document playlist operation and low-end validation

**Files:**
- Modify: README.md
- Modify: docs/development.md
- Modify: docs/architecture/architecture-boundaries.md
- Modify: docs/performance/transition-benchmark.md

**Interfaces:**
- Produces: accurate user/developer documentation for playlist CRUD/switching, selection-vs-live behavior, compatibility storage, and Celeron/4 GB validation procedure.

- [ ] **Step 1: Write documentation checks.** Identify the exact required terms for the documentation review: New Playlist, Rename Playlist, Delete Playlist, Program unchanged, metadata-only, 30-60%, and 300,000,000.
- [ ] **Step 2: Run the text check before edits.** Run rg -n "New Playlist|Rename Playlist|Delete Playlist|metadata-only" README.md docs; expected: the new playlist guidance is absent.
- [ ] **Step 3: Update the docs.** Document the visible workflow, active playlist semantics, no implicit take-live behavior, project compatibility, targeted/full CTest commands, and the fact that CPU/working-set claims require a real target-device measurement.
- [ ] **Step 4: Verify documentation and gates.** Run git diff --check, the full debug/release CTest gates, the N4000 benchmark, and shekinah_hotspots.
- [ ] **Step 5: Commit.** git add README.md docs/development.md docs/architecture/architecture-boundaries.md docs/performance/transition-benchmark.md; git commit -m "docs: document playlist workflows and low-end validation"

## Final integration and verification

After Task 34, run the complete local CI-equivalent gate from a clean generated build state without modifying source:

`powershell
cmake --preset windows-ucrt64-debug
cmake --build --preset windows-ucrt64-debug --parallel 2
ctest --test-dir build/windows-ucrt64-debug --output-on-failure

cmake --preset windows-ucrt64-release
cmake --build --preset windows-ucrt64-release --parallel 2
ctest --test-dir build/windows-ucrt64-release --output-on-failure

cmake --build --preset windows-ucrt64-debug --target shekinah_hotspots
cmake --build --preset windows-ucrt64-debug --target shekinah_n4000_bench --parallel 2
.\\build\\windows-ucrt64-debug\\shekinah_n4000_bench.exe --duration-seconds 5 --json playlist-n4000.json --summary playlist-n4000.txt

git diff --check
git status --short
git log --oneline -35
`

The final report must include the exact debug/release test counts and durations, the performance-lane result, the hotspot result, the benchmark output, the commit count, and whether real Intel Celeron hardware validation was performed. If the actual Celeron run is unavailable, report the hardware CPU/4 GB acceptance as unverified rather than inferring it from the development machine.
