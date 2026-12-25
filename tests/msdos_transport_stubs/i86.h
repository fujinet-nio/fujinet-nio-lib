/* Host stand-in for Open Watcom's <i86.h>: just enough to run the MS-DOS
 * FUJINET.SYS transports against a fake driver. A far pointer cannot be split
 * into segment and offset on the host, so FP_OFF() remembers it instead. */
#ifndef FN_TEST_I86_H
#define FN_TEST_I86_H

#include <stdint.h>

struct WORDREGS { uint16_t ax, bx, cx, dx, si, di, cflag; };
struct BYTEREGS { uint8_t al, ah, bl, bh, cl, ch, dl, dh; };
union REGS { struct WORDREGS x, w; struct BYTEREGS h; };
struct SREGS { uint16_t es, cs, ss, ds; };

#define INTR_CF 1

extern void *fn_test_far_pointer;
#define FP_OFF(p) (fn_test_far_pointer = (void *)(p), 0u)
#define FP_SEG(p) 0u

int int86x(int number, union REGS *in, union REGS *out, struct SREGS *sregs);

#endif
