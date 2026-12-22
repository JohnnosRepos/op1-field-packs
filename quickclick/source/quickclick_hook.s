/* Quick Click's two routines at the unit's click (OS 1.7.3+0). It holds no instruction of the firmware.
 *
 * The unit's metronome makes its click in one of two routines of the firmware, one for each of the metronome's two
 * sounds, each called once an audio block on the audio thread by one caller, and each adding the click into the
 * sound's two buffers. The pack's table (quickclick_table.s, made from profile.json) has the loader put a JUMP.a to
 * quickclick_click_a or quickclick_click_b over the first eight bytes of the routine, and copy the instructions those
 * bytes held (a few whole ones, none relative to its own place) into a room of this pack's zeroed data with a JUMP.a
 * back behind them: a CALL of the room is the firmware's routine as it always was, returning to the one who called it.
 *
 * What a routine of ours does, as the meter's hook (the looper's) does it:
 *   1. Nothing is pushed before the call of the room: the caller's return address (RETS) is kept in a word of the
 *      pack's own zeroed data, so that SP and every word at and above it are the caller's at the call. The routine of the
 *      firmware has one caller on one thread and is never entered again before it has returned, so one word is
 *      enough. Writing it takes R3 and P1, which a call may change and which carry no argument.
 *   2. quickclick_click_before() (compiled, which keeps what it must keep) runs with R0 to R2, P0 and P2 pushed around
 *      it, and the twelve bytes of argument space every call must have (tools/stub_calls.py).
 *   3. CALL the room: the firmware's routine, once, with the registers and the stack the caller gave it.
 *   4. quickclick_click_after() runs with every register the routine left pushed around it.
 *   5. RETS is taken back from its word, the registers popped, and RTS goes back to the caller as the routine would.
 */
.text
.align 2

.global quickclick_click_a
.type quickclick_click_a, STT_FUNC
quickclick_click_a:
    R3 = RETS;
    P1.H = click_back_a;
    P1.L = click_back_a;
    [P1] = R3;
    [--SP] = R0;
    [--SP] = R1;
    [--SP] = R2;
    [--SP] = P0;
    [--SP] = P2;
    SP += -12;
    CALL quickclick_click_before;
    SP += 12;
    P2 = [SP++];
    P0 = [SP++];
    R2 = [SP++];
    R1 = [SP++];
    R0 = [SP++];
    CALL click_room_a;
    [--SP] = ASTAT;
    [--SP] = R0;
    [--SP] = R1;
    [--SP] = R2;
    [--SP] = R3;
    [--SP] = P0;
    [--SP] = P1;
    [--SP] = P2;
    SP += -12;
    CALL quickclick_click_after;
    SP += 12;
    P1.H = click_back_a;
    P1.L = click_back_a;
    R1 = [P1];
    RETS = R1;
    P2 = [SP++];
    P1 = [SP++];
    P0 = [SP++];
    R3 = [SP++];
    R2 = [SP++];
    R1 = [SP++];
    R0 = [SP++];
    ASTAT = [SP++];
    RTS;
.size quickclick_click_a, .-quickclick_click_a

.global quickclick_click_b
.type quickclick_click_b, STT_FUNC
quickclick_click_b:
    R3 = RETS;
    P1.H = click_back_b;
    P1.L = click_back_b;
    [P1] = R3;
    [--SP] = R0;
    [--SP] = R1;
    [--SP] = R2;
    [--SP] = P0;
    [--SP] = P2;
    SP += -12;
    CALL quickclick_click_before;
    SP += 12;
    P2 = [SP++];
    P0 = [SP++];
    R2 = [SP++];
    R1 = [SP++];
    R0 = [SP++];
    CALL click_room_b;
    [--SP] = ASTAT;
    [--SP] = R0;
    [--SP] = R1;
    [--SP] = R2;
    [--SP] = R3;
    [--SP] = P0;
    [--SP] = P1;
    [--SP] = P2;
    SP += -12;
    CALL quickclick_click_after;
    SP += 12;
    P1.H = click_back_b;
    P1.L = click_back_b;
    R1 = [P1];
    RETS = R1;
    P2 = [SP++];
    P1 = [SP++];
    P0 = [SP++];
    R3 = [SP++];
    R2 = [SP++];
    R1 = [SP++];
    R0 = [SP++];
    ASTAT = [SP++];
    RTS;
.size quickclick_click_b, .-quickclick_click_b

/* Zeroed data, which the loader clears when it loads the pack. The rooms: the bytes a trampoline copies (twelve for
 * the first routine, eight for the second) and the eight of the jump back, filled by the loader when it applies the
 * table. click_back_*: the caller's return address. */
.section .bss
.balign 4
.global click_room_a
.type click_room_a, STT_OBJECT
click_room_a:
    .space 20
.size click_room_a, .-click_room_a
.global click_room_b
.type click_room_b, STT_OBJECT
click_room_b:
    .space 16
.size click_room_b, .-click_room_b
.type click_back_a, STT_OBJECT
click_back_a:
    .space 4
.size click_back_a, .-click_back_a
.type click_back_b, STT_OBJECT
click_back_b:
    .space 4
.size click_back_b, .-click_back_b
