# Inspector Save Validation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Prevent unsupported Inspector saves from appearing clickable while preserving Song editing.

**Architecture:** Keep validation in `InspectorDialog`, where the Save button is owned. Track the button and a validation label, then refresh them whenever content, cue, or save-handler state changes. The main-window persistence boundary remains Song-only.

**Tech Stack:** C++20, Qt 6 Widgets, Catch2, CMake/CTest.

## Global Constraints

- Use strict TDD: write and run the failing UI test before production changes.
- Do not add Sermon persistence in this focused fix.
- Preserve the non-modal Inspector and its existing Save-without-close behavior for Songs.
- Keep the change lightweight for low-end hardware: no timers, polling, or extra allocations per repaint.

---

### Task 1: Add the failing Sermon validation test

**Files:**
- Modify: `tests/ui/inspector_dialog_test.cpp`

**Interfaces:**
- Consumes: `InspectorDialog::show_slide`, `InspectorDialog::set_save_handler`, and the existing `inspector-buttons` object.
- Produces: A regression assertion that unsupported Sermon saves are rejected at the UI boundary.

- [ ] **Step 1: Write the failing test**

Add a test after the existing Inspector Song test:

```cpp
TEST_CASE("Inspector validates Sermon slides as read-only") {
    ensure_qapplication();
    InspectorDialog dialog;
    bool saved = false;
    dialog.set_save_handler([&](CueId, std::string, std::vector<std::string>, FitMode,
                                std::optional<LyricsTransition>) { saved = true; });
    dialog.show_slide(ContentRef::sermon("sermon-a"),
                      CueId{"slide-1"},
                      "Sermon slide",
                      {"Imported image"},
                      FitMode::cover);

    auto* buttons = dialog.findChild<QDialogButtonBox*>(QStringLiteral("inspector-buttons"));
    auto* validation = dialog.findChild<QLabel*>(QStringLiteral("inspector-validation"));
    REQUIRE(buttons != nullptr);
    REQUIRE(validation != nullptr);
    REQUIRE_FALSE(buttons->button(QDialogButtonBox::Save)->isEnabled());
    REQUIRE(validation->isVisible());
    REQUIRE(validation->text().contains(QStringLiteral("read-only"), Qt::CaseInsensitive));

    buttons->button(QDialogButtonBox::Save)->click();
    REQUIRE_FALSE(saved);
}
```

- [ ] **Step 2: Run the focused test to verify it fails**

Run:

```powershell
ctest --test-dir build/windows-ucrt64-debug -R "Inspector validates Sermon slides as read-only" --output-on-failure
```

Expected: FAIL because the current dialog has no `inspector-validation` label and leaves Save enabled.

- [ ] **Step 3: Commit the failing test**

```powershell
git add tests/ui/inspector_dialog_test.cpp
git commit -m "test: require inspector save validation"
```

### Task 2: Implement Inspector validation

**Files:**
- Modify: `src/ui/features/inspect_slide/include/shekinah/ui/inspector_dialog.hpp`
- Modify: `src/ui/features/inspect_slide/inspector_dialog.cpp`

**Interfaces:**
- Consumes: `domain::ContentRef`, `domain::CueId`, and the installed `SaveHandler`.
- Produces: `inspector-validation`, disabled Save for unsupported/unavailable states, and enabled Save for valid Songs.

- [ ] **Step 1: Add dialog state and refresh declaration**

Declare an out-of-line `set_save_handler(SaveHandler handler)`, add `refresh_save_validation()`, and store `QLabel* validation_` and `QPushButton* save_button_`.

- [ ] **Step 2: Add the validation label and state refresh**

Create a hidden word-wrapped label named `inspector-validation`. Refresh state after `set_save_handler`, `show_inspector`, and `show_slide`:

```cpp
const bool supported = content_.kind == domain::ContentKind::song;
const bool available = supported && !cue_.empty() && static_cast<bool>(save_handler_);
save_button_->setEnabled(available);
validation_->setVisible(!available);
validation_->setText(!supported
                         ? QStringLiteral("Sermon slides are read-only in Inspector.")
                         : QStringLiteral("Saving is unavailable for this Inspector."));
```

Keep `emit_save()` as a final guard so unsupported state cannot reach the handler.

- [ ] **Step 3: Run the focused Inspector tests**

Run:

```powershell
ctest --test-dir build/windows-ucrt64-debug -R "Inspector" --output-on-failure
```

Expected: all Inspector tests pass, including the new Sermon validation test and the existing Song save test.

- [ ] **Step 4: Commit the implementation**

```powershell
git add src/ui/features/inspect_slide/include/shekinah/ui/inspector_dialog.hpp src/ui/features/inspect_slide/inspector_dialog.cpp
git commit -m "fix: validate inspector save eligibility"
```

### Task 3: Run the relevant repository gates

**Files:**
- No source changes.

- [ ] **Step 1: Build the debug target**

```powershell
cmake --build --preset windows-ucrt64-debug --parallel 2
```

Expected: exit code 0.

- [ ] **Step 2: Run the full debug test suite**

```powershell
ctest --test-dir build/windows-ucrt64-debug --output-on-failure
```

Expected: 0 failed tests.

- [ ] **Step 3: Check the worktree**

```powershell
git diff --check
git status --short
```

Expected: no diff-check errors and no uncommitted files.
