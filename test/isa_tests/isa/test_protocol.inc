; Shared ISA protocol, corresponding to ATmega's exported result symbols.
; These are CPU byte addresses; both fields are exactly one byte.
; Address ownership stays here, not in the Python runner. No BSS is allocated.
.ifndef TEST_PROTOCOL_INCLUDED
TEST_PROTOCOL_INCLUDED = 1

test_case    = $2003
final_result = $2004
.export test_case, final_result

; Record the scenario BEFORE setup or the instruction under test.
.macro TEST_CASE number
    .assert number >= 1 .and number <= 255, error, "case must fit in one byte"
    lda #number
    sta test_case
.endmacro

; ---------------------------------------------------------------------------
; Optional per-case stack side-effect check.
; slot: $0100+SP while the target runs, armed with SFX_CANARY beforehand.
; SFX_CHECK runs after the target and before the first later stack write
; (such as the check's own PHP, which would overwrite the slot). Code between
; the target and the check (such as path code after a branch) must neither
; write the stack nor change N/Z. SFX_CHECK compares N/Z with the expected
; status by branches, then requires DEC slot to give zero. Only N/Z and the
; slot change; afterwards N=0 and Z=1, so a following PHP check compares the
; status with ((status & $7D) + $02). No PLP or saved state.
; A test that cannot use SFX_CHECK as written (for example, because the check
; would use the instruction under test) defines a local macro with the same
; contract in its own file.
; Limitation: only a write of a value other than the canary is detected. A
; stray push of a register that holds the canary at that point leaves the
; slot unchanged and is not detected.
; ---------------------------------------------------------------------------
SFX_CANARY = $01 ; DEC gives zero

.macro SFX_ARM slot
    lda #SFX_CANARY
    sta slot
.endmacro

; Arm $01FF, then record the case: for targets that run with SP=$FF.
; A and N/Z end as after TEST_CASE alone.
.macro SFX_TEST_CASE number
    SFX_ARM $01FF
    TEST_CASE number
.endmacro

.macro SFX_CHECK slot, status
    .local bad, ok
    .if status & $80
    bpl bad
    .else
    bmi bad
    .endif
    .if status & $02
    bne bad
    .else
    beq bad
    .endif
    dec slot
    beq ok
bad:
    jmp fail
ok:
.endmacro

.endif
