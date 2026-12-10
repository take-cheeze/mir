/* This file is a part of MIR project.
   Copyright (C) 2018-2024 Vladimir Makarov <vmakarov.gcc@gmail.com>.
*/

#ifndef MIR_GEN_H

#define MIR_GEN_H

#include "mir.h"

#ifndef MIR_NO_GEN_DEBUG
#define MIR_NO_GEN_DEBUG 0
#endif

#ifdef __cplusplus
extern "C" {
#endif

extern void MIR_gen_init (MIR_context_t ctx);
extern void MIR_gen_set_debug_file (MIR_context_t ctx, FILE *f);
extern void MIR_gen_set_debug_level (MIR_context_t ctx, int debug_level);
extern void MIR_gen_set_optimize_level (MIR_context_t ctx, unsigned int level);
extern void *MIR_gen (MIR_context_t ctx, MIR_item_t func_item);
extern void MIR_set_gen_interface (MIR_context_t ctx, MIR_item_t func_item);
extern void MIR_set_lazy_gen_interface (MIR_context_t ctx, MIR_item_t func_item);
extern void MIR_set_lazy_bb_gen_interface (MIR_context_t ctx, MIR_item_t func_item);
extern void MIR_gen_finish (MIR_context_t ctx);

/* A hook called when the machine code of a function is made, before it can run: its address and length, and its frame
   (x86-64: fp_p when the function has the frame pointer frame, so CFA = bp + 16 and bp is saved at CFA - 16; the
   callee-saved hard regs it saves, at those offsets from bp), and the code of each call insn in it, with the insn's
   prototype (a call is known by its prototype item), and the code offset of each mark insn (MIR_new_mark_insn) that
   reached the code, in code order (a mark copied by an optimization is there once per copy). Setting a hook makes
   every function with a frame keep the frame pointer. Used to describe the code to an unwinder (unwind tables) and to
   a debugger (line tables, from marks).
   riscv64: a function with a frame keeps fp (s0) as always, CFA = fp + cfa_off, and the saved regs include fp and ra
   (at fp + 0 and fp + 8) with the callee-saved ones, all by their offsets from fp.
   aarch64: every function with a frame has one (fp_p); CFA = fp (x29) + cfa_off, the frame's size; fp and lr (x30)
   are among the saved regs (at fp + 0 and fp + 8), a saved vector reg at the offset of its low 8 bytes. */
typedef struct MIR_gen_call {
  MIR_item_t proto;
  size_t start, end; /* offsets in the code */
} MIR_gen_call_t;
typedef struct MIR_gen_mark {
  uint64_t id;   /* the mark insn's */
  size_t offset; /* of the code that follows it */
} MIR_gen_mark_t;
typedef struct MIR_gen_frame {
  int fp_p;
  int nsaved;
  int saved_reg[32];       /* MIR hard reg numbers */
  long long saved_off[32]; /* from the frame pointer */
  long long cfa_off;       /* riscv64, aarch64: CFA = fp + cfa_off (fp and ra are among the saved regs); 0 on x86-64 */
  MIR_gen_call_t *calls;
  size_t ncalls, calls_cap;
  /* Only after MIR_gen_set_relocatable (ctx, TRUE): */
  int reloc_ok_p; /* FALSE when the code holds an address the relocations do not cover */
  struct MIR_gen_reloc *rels;
  size_t nrels, rels_cap;
  MIR_gen_mark_t *marks;
  size_t nmarks, marks_cap;
} MIR_gen_frame_t;
typedef void (*MIR_gen_code_hook_t) (MIR_context_t ctx, MIR_item_t func_item, uint8_t *code,
                                     size_t code_len, const MIR_gen_frame_t *frame, void *data);
extern void MIR_gen_set_code_hook (MIR_context_t ctx, MIR_gen_code_hook_t hook, void *data);

/* Relocatable code (x86-64, riscv64, aarch64): no item address is folded into an instruction's immediate or displacement,
   and the hook's frame lists every place in the code that holds one, so the code can be saved and later
   put at another address in another process.  Each relocation, with S the value of the item's address
   (as MIR code sees it: a function's thunk, an import's resolved address, a data item's data) and B the
   address of the code:
     ABS64: the 8 bytes at offset are S + addend.
     SELF64: the 8 bytes at offset are B + addend (an address in the function itself, e.g. switch tables).
     CALL/JMP: the 6 bytes at offset are a call/jmp to S.  slot is the offset of an 8-byte slot in the
       code that the insn can use: "ff 15/25 disp32(rip)" through the slot holding S, or, when S is in
       range, "40 e8/e9 rel32".  The hook sees the form chosen for this address.
     MOVW64 (aarch64): the 4 insns at offset are "movz Xd, #S[15:0]; movk Xd, #S[31:16], lsl 16; movk ...
       lsl 32; movk ... lsl 48" with S + addend (only the 16-bit immediates change).  On aarch64 a call is
       "blr Xn" after such a load of its target: there is no CALL/JMP relocation.
   riscv64 code holds an address only in its constant pool (ABS64) and switch tables (SELF64): no CALL/JMP.
   MIR_gen_builtin_addr gives the address of MIR's own helpers (import items named mir.*). */
typedef enum {
  MIR_GEN_RELOC_ABS64,
  MIR_GEN_RELOC_SELF64,
  MIR_GEN_RELOC_CALL,
  MIR_GEN_RELOC_JMP,
  MIR_GEN_RELOC_MOVW64
} MIR_gen_reloc_kind_t;
typedef struct MIR_gen_reloc {
  MIR_gen_reloc_kind_t kind;
  size_t offset, slot;
  MIR_item_t item; /* NULL for SELF64 */
  int64_t addend;
} MIR_gen_reloc_t;
extern void MIR_gen_set_relocatable (MIR_context_t ctx, int relocatable_p);
extern void *MIR_gen_builtin_addr (MIR_context_t ctx, const char *name);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef MIR_GEN_H */
