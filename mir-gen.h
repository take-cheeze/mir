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
   a debugger (line tables, from marks). */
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
  int saved_reg[16];       /* MIR hard reg numbers */
  long long saved_off[16]; /* from the frame pointer */
  MIR_gen_call_t *calls;
  size_t ncalls, calls_cap;
  MIR_gen_mark_t *marks;
  size_t nmarks, marks_cap;
} MIR_gen_frame_t;
typedef void (*MIR_gen_code_hook_t) (MIR_context_t ctx, MIR_item_t func_item, uint8_t *code,
                                     size_t code_len, const MIR_gen_frame_t *frame, void *data);
extern void MIR_gen_set_code_hook (MIR_context_t ctx, MIR_gen_code_hook_t hook, void *data);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef MIR_GEN_H */
