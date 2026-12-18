# 02 - Implement wrapper over disasm C ABI

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Implement `disasmpp::Decode` in `disasm-pp/src/disasm.cpp` as a pure translation layer over `disasm`'s existing, unmodified C functions (`X86_InitInstruction`, `X86_GetInstruction`, `X86_CloseInstruction`, from `disasm/include/disasm/disasm_x86.h`): zero-initialize a local `_INSTRUCTION`, call `X86_InitInstruction`, call `X86_GetInstruction` at `code.data()` with flags derived from `Mode`, check `VALID_INSTRUCTION`/`ErrorOccurred`, translate the fields that succeed into a `DecodedInstruction`, and always call `X86_CloseInstruction` on every return path — success or failure — before returning. No decode logic is written in this task; every byte of actual disassembly happens inside the `X86_*` calls.

## Files

- **Create** `disasm-pp/src/disasm.cpp`:
  ```cpp
  #include <disasm-pp/disasm.hpp>

  #include <disasm/disasm_x86.h>

  #include <cstring>

  namespace disasmpp {

  namespace {

  /// Scope-exit guard pairing X86_InitInstruction with X86_CloseInstruction.
  /// This is the one place in this wrapper where RAII adds genuine value:
  /// disasm hands the caller a classic C init/close lifecycle
  /// (X86_InitInstruction must be matched by exactly one X86_CloseInstruction
  /// call, on every path, including early returns on decode failure), and
  /// that pairing is exactly the kind of resource-lifetime problem RAII
  /// solves well. This is not a general "wrap disasm in RAII" policy — it is
  /// narrowly scoped to this one init/close pair.
  class InstructionCloseGuard {
   public:
    explicit InstructionCloseGuard(_INSTRUCTION& instruction) : instruction_(instruction) {}
    ~InstructionCloseGuard() { X86_CloseInstruction(&instruction_); }

    InstructionCloseGuard(const InstructionCloseGuard&) = delete;
    InstructionCloseGuard& operator=(const InstructionCloseGuard&) = delete;

   private:
    _INSTRUCTION& instruction_;
  };

  /// Maps disasmpp::Mode to the DWORD flag value X86_GetInstruction expects.
  /// Returns false for a Mode value disasm-pp does not recognize (defensive;
  /// Mode is a closed enum today, but this keeps the mapping's failure path
  /// explicit rather than silently defaulting).
  bool ModeToDisasmFlags(Mode mode, DWORD& flags_out) noexcept {
    switch (mode) {
      case Mode::X86:
        flags_out = 0;  // exact flag constant per disasm_x86.h's DISASM_MODE
        return true;
      case Mode::X64:
        flags_out = 0;  // exact flag constant per disasm_x86.h's DISASM_MODE
        return true;
    }
    return false;
  }

  }  // namespace

  [[nodiscard]] std::expected<DecodedInstruction, DecodeError> Decode(
      std::span<const std::byte> code, Mode mode) noexcept {
    if (code.empty()) {
      return std::unexpected(DecodeError::BufferTooShort);
    }

    DWORD flags = 0;
    if (!ModeToDisasmFlags(mode, flags)) {
      return std::unexpected(DecodeError::UnsupportedMode);
    }

    _INSTRUCTION instruction;
    std::memset(&instruction, 0, sizeof(instruction));
    X86_InitInstruction(&instruction);
    InstructionCloseGuard close_guard(instruction);

    auto* address = reinterpret_cast<U8*>(const_cast<std::byte*>(code.data()));
    if (!X86_GetInstruction(&instruction, address, flags) ||
        !VALID_INSTRUCTION((&instruction))) {
      return std::unexpected(DecodeError::InvalidInstruction);
    }

    DecodedInstruction result;
    result.length = instruction.Length;
    result.opcode_length = instruction.OpcodeLength;
    result.is_rip_relative = false;  // populated from instruction.Operands[]
                                      // RIP-relative addressing-mode fields;
                                      // exact field(s) confirmed against
                                      // disasm_x86.h's INSTRUCTION_OPERAND
                                      // layout during implementation, then
                                      // exercised by story 03.0's decode
                                      // battery (case c, the x64 RIP-relative
                                      // load)
    return result;
  }

  }  // namespace disasmpp
  ```
- **Modify** `disasm-pp/CMakeLists.txt`: no change needed if story 01.0's `file(GLOB SOURCES src/*.cpp include/disasm-pp/*.hpp)` already matches the new `disasm.cpp`/`disasm.hpp` pair; re-run `cmake -S . -B build` to confirm the glob picks up the new source without a manual edit (per `CLAUDE.md`'s note that `file(GLOB ...)` requires a re-run of CMake after adding files).

## Functions and Classes

- `disasmpp::(anonymous namespace)::InstructionCloseGuard` — RAII guard whose destructor calls `X86_CloseInstruction`; constructed immediately after `X86_InitInstruction` succeeds so every return path (including the early `InvalidInstruction` return) still closes the instruction.
- `disasmpp::(anonymous namespace)::ModeToDisasmFlags(Mode, DWORD&) noexcept` — translates `disasmpp::Mode` into the raw flag value `X86_GetInstruction` expects; returns `false` for an unrecognized mode.
- `disasmpp::Decode(std::span<const std::byte>, Mode) noexcept` — implementation of the function declared in task 01; the wrapper's sole entry point.

## Constraints

- `X86_CloseInstruction` must run on every return path out of `Decode`, success or failure — this is why `InstructionCloseGuard` is constructed immediately after `X86_InitInstruction`, before any early return is possible, rather than calling `X86_CloseInstruction` manually at each return site (which risks a forgotten call on a future edit).
- No field is set on `DecodedInstruction` without a corresponding value read from disasm's `_INSTRUCTION`/`INSTRUCTION_OPERAND` fields — `is_rip_relative` in particular must be derived from the operand addressing-mode fields disasm already populates during decode, not computed by re-inspecting the raw bytes independently in `disasm-pp`.
- `const_cast<std::byte*>(code.data())` is necessary because `X86_GetInstruction` takes a non-`const` `U8*` even though it does not write through that pointer during a normal decode; this cast is confined to this one call site and documented inline, not exported as part of the public API (the public `Decode` signature takes `std::span<const std::byte>`, preserving the caller-facing const-correctness).
- The exact `DISASM_MODE` flag constants in `ModeToDisasmFlags` must be filled in from `disasm/include/disasm/disasm_x86.h`'s real flag definitions during implementation — the `0` placeholders shown above are illustrative only and must not ship as literal zeros if the real flags differ.
- No file under `disasm/` is modified to make this implementation work — if a disasm field this task needs turns out not to exist, that is a signal to revisit `DecodedInstruction`'s shape (task 01) or escalate the gap, never to add a field to `disasm`'s structs.

## Tests

Build `disasm-pp` and confirm it links. A full smoke test (decoding a real NOP byte and checking the result) is task 03 of this story; this task's own verification is build/link success plus a manual trace confirming `X86_CloseInstruction` executes on both the success and the `InvalidInstruction` early-return paths (e.g. a temporary debug print removed before commit, or a debugger breakpoint during manual verification).

## Success criteria

- [ ] `cmake --build build --target disasm-pp` succeeds with the new `disasm.cpp` compiled in.
- [ ] `grep -n 'X86_CloseInstruction' disasm-pp/src/disasm.cpp` shows exactly one call site, inside `InstructionCloseGuard`'s destructor — not duplicated at each return statement.
- [ ] `grep -rn '_INSTRUCTION\|VALID_INSTRUCTION\|NEXT_INSTRUCTION\|X86_' disasm-pp/include/disasm-pp/disasm.hpp` returns no match — every disasm-facing symbol stays confined to `disasm-pp/src/disasm.cpp`.
- [ ] `git diff -- disasm/` remains empty after this task, consistent with the milestone's Non-goals.
