/* Copy Paste's two small routines inside the unit's clipboard work (OS 1.7.3), so that the lifts and drops of one copy
 * or one paste make one step of the unit's undo. Neither holds an instruction of the firmware.
 *
 * In the jobs of the tape's lift-all, of its drop and of its drop onto one track, the unit begins a step of its undo just before the edit: it
 * sets the step's tag to -1, works out how many chunks of the tape's storage the edit needs (0 for a lift; for a
 * drop, the chunks the drop's range spans, times the lifted tracks, whose count it holds in R5), and calls undo_begin
 * (0x8fc23128) with those two. The loader writes a call of the routine below over those eight bytes
 * (copypaste_table.s, made from profile.json): the routine works the two numbers out as the unit does and hands them
 * to copypaste_undo_begin (copypaste.cpp), which calls undo_begin itself, or, inside Copy Paste's own work after its
 * first job, only makes room as undo_begin would, so the job joins the step already begun.
 *
 *   0x8f00ace6  in the drop job: the tag, the chunks times the tracks, the call. Returns to 0x8f00acee.
 *   0x8f00b258  in the lift-all job: the tag, no chunks, the call. Returns to 0x8f00b260.
 *   0x8f00ac32  in the job of a drop onto one track (the drop key's; 0.4): the last step of the chunks the range
 *               spans (one more), the tag, the call. Returns to 0x8f00ac3a.
 *
 * The call the loader writes leaves the return address in RETS; the routine keeps it on the stack around its own
 * call and gives that call the twelve bytes of argument space every call must have.
 */
.text
.align 2

.global op1f_cp_drop_begin
.type op1f_cp_drop_begin, STT_FUNC
op1f_cp_drop_begin:
    R1 = -1;
    R0 *= R5;                           /* the chunks of the range, times the lifted tracks */
    [--SP] = RETS;
    SP += -12;
    CALL copypaste_undo_begin;
    SP += 12;
    RETS = [SP++];
    RTS;
.size op1f_cp_drop_begin, .-op1f_cp_drop_begin

.global op1f_cp_lift_begin
.type op1f_cp_lift_begin, STT_FUNC
op1f_cp_lift_begin:
    R1 = -1;
    R0 = 0;                             /* a lift needs no chunks */
    [--SP] = RETS;
    SP += -12;
    CALL copypaste_undo_begin;
    SP += 12;
    RETS = [SP++];
    RTS;
.size op1f_cp_lift_begin, .-op1f_cp_lift_begin

.global op1f_cp_track_begin
.type op1f_cp_track_begin, STT_FUNC
op1f_cp_track_begin:
    R0 += 1;                            /* the chunks the range spans */
    R1 = -1;
    [--SP] = RETS;
    SP += -12;
    CALL copypaste_undo_begin;
    SP += 12;
    RETS = [SP++];
    RTS;
.size op1f_cp_track_begin, .-op1f_cp_track_begin
