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
    .ifndef SFX_ENABLED
    .else
    SFX_ARM $01FF ; files whose targets run with SP=$FF
    .endif
    lda #number ; A and N/Z end exactly as before
    sta test_case
.endmacro

; ---------------------------------------------------------------------------
; Stack side-effect check, run by each test's own check right after the
; target and before that check's first PHP (a PHP would overwrite the slot).
; slot: $0100+SP while the target runs, armed with SFX_CANARY beforehand.
; SFX_CHECK compares N/Z with the expected status by branches, then requires
; DEC slot (INC slot in a file that defines SFX_USE_INC) to give zero. Only
; N/Z and the slot change; afterwards N=0 and Z=1, so a following PHP check
; compares the status with ((status & $7D) + $02). No JSR, PLP or saved state.
; SFX_USE_INC is for the DEC test, which must not rely on DEC to check itself.
; Limitation: only a write of a value other than SFX_CANARY is detected. A
; stray push of a register that holds the canary ($01, or $FF with
; SFX_USE_INC) at that point leaves the slot unchanged and is not detected.
; ---------------------------------------------------------------------------
.ifndef SFX_USE_INC
SFX_CANARY = $01 ; DEC gives zero
.else
SFX_CANARY = $FF ; INC gives zero
.endif

.macro SFX_ARM slot
    lda #SFX_CANARY
    sta slot
.endmacro

; Slot only, for checks whose N/Z are verified elsewhere.
.macro SFX_SLOT slot
    .local ok
    .ifndef SFX_USE_INC
    dec slot
    .else
    inc slot
    .endif
    beq ok
    jmp fail
ok:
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
    .ifndef SFX_USE_INC
    dec slot
    .else
    inc slot
    .endif
    beq ok
bad:
    jmp fail
ok:
.endmacro

.endif
