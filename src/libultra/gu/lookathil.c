/* gu/lookathil.c -- guLookAtHiliteF and guLookAtHilite, vram
 * 0x801C48A0-0x801C52F8. Two functions, no
 * pad between them (the seams themselves are pads: 12 bytes at 0x801C4894
 * below, 8 bytes at 0x801C52F8 above -- both proofs), one object. The first
 * function is 609 instructions; its first half -- the three Gram-Schmidt steps
 * and the matrix -- is gu/lookat.c's function instruction for instruction,
 * which matched 449/449 on its first try. The same three facts apply here:
 * the len values are computed in DOUBLE (this object's .rodata holds -1.0 and
 * 1.0 as doubles for exactly that reason), the reciprocal square roots are the
 * builtin sqrtf with its c.eq.s/bc1t/jal fixup path, and a double constant
 * used more than once is hoisted by cse into a callee-saved GPR pair.
 *
 * What this object adds over lookat.c, read off the ROM:
 *
 *  * Twenty arguments, not ten: 5 registers + 19 stack words. The frame is
 *    0x78, so the incoming stack arguments begin at 0x88($sp) -- and xEye,
 *    the fourth register argument, is spilled to 0x1C($sp) and read back
 *    from there, where the matrix rows want it.
 *  * twidth/theight are INTEGERS: cvt.s.w at 0x801C4C9C and sll 2 / sll 1 on
 *    the same slots.
 *  * The caller's two light vectors are normalised IN PLACE -- the swc1 at
 *    0x801C4BA4 and 0x801C4D94 write over argument slots 0xA8/0xAC/0xB0 and
 *    0xB4/0xB8/0xBC -- because the parameters are reused as destinations,
 *    exactly the up vector's role in the Gram-Schmidt block.
 *  * Each light then takes the half-angle vector (direction + look), tests
 *    its length against 0.1 -- twice, as two separate pool doubles,
 *    0x8010C2B0 and 0x8010C2C0 -- and on >= writes
 *    twidth*4 + (hilite . axis)*twidth*2 into the Hilite, and on < the plain
 *    twidth*2 texture centre. The whole Hilite is four s32 fields, +0x0/+0x4
 *    by the first light, +0x8/+0xC by the second; the taken branch's store is
 *    an swc1 of a trunc.w.s, the untaken one a plain sw of an integer.
 *  * The six dir[] byte stores are this object's FTOFRAC8, and its clamp bound
 *    is the second inline lui -- 0x42FE0000, which is 127.0f, NOT a rounding
 *    constant: v = 0x7F; if (x*128.0f < 127.0f) v = (s32)(x*128.0f). Both
 *    constants are li.s (the hazard the first draft of io/devmgr.c documented
 *    -- no pool entries here). The &0xff of the published macro is free: the
 *    stores are sb. They land at +0x8/+0x9/+0xA and +0x18/+0x19/+0x1A, and
 *    the colour block fills +0x0..+0x7 and +0x10..+0x17 with {0,0x80,0} for
 *    the second light; sched1 interleaves these byte stores among the matrix's
 *    float multiplies, exactly as gu/lookat.c's equivalent block did.
 *
 * .rodata: this object owns 0x8010C2A0-0x8010C2C8 -- five doubles, -1.0, 1.0,
 * 0.1, 1.0, 0.1. Five, not three, because the period assembler pooled each
 * li.d where it met it with no deduplication, the same shape gu/perspective.c
 * has. (The decode doc's step-4 prose says "254.0"; the ROM's immediate is the
 * 0x42FE0000 the same sentence quotes, which is 127.0f.) The run reaches
 * 0x8010C2D0; the last eight bytes are the NEXT object's alignment and stay in
 * the surrounding asm rodata run, as with cosf.c and sinf.c.
 *
 * Written as the SDK's own source: structure, names and comments are the
 * reference decompilations' (both clones carry src/gu/lookathil.c with the
 * identical text); the types come from PR/gu.h's Light/LookAt/Hilite and the
 * FTOFRAC8/MIN macros exactly as they spell them, and only Matrix (the f32
 * [4][4]) is declared in guint.h alongside them there.
 */
#include "guint.h"

void guLookAtHiliteF(f32 mf[4][4], LookAt *l, Hilite *h,
		f32 xEye, f32 yEye, f32 zEye,
		f32 xAt,  f32 yAt,  f32 zAt,
		f32 xUp,  f32 yUp,  f32 zUp,
		f32 xl1,  f32 yl1,  f32 zl1,   /* light 1 direction */
		f32 xl2,  f32 yl2,  f32 zl2,   /* light 2 direction */
		s32 twidth, s32 theight)	     /* highlight txtr size*/
{
	f32	len, xLook, yLook, zLook, xRight, yRight, zRight;
	f32	xHilite, yHilite, zHilite;

	guMtxIdentF(mf);

	xLook = xAt - xEye;
	yLook = yAt - yEye;
	zLook = zAt - zEye;

	/* Negate because positive Z is behind us: */
	len = -1.0 / sqrtf (xLook*xLook + yLook*yLook + zLook*zLook);
	xLook *= len;
	yLook *= len;
	zLook *= len;

	/* Right = Up x Look */

	xRight = yUp * zLook - zUp * yLook;
	yRight = zUp * xLook - xUp * zLook;
	zRight = xUp * yLook - yUp * xLook;
	len = 1.0 / sqrtf (xRight*xRight + yRight*yRight + zRight*zRight);
	xRight *= len;
	yRight *= len;
	zRight *= len;

	/* Up = Look x Right */

	xUp = yLook * zRight - zLook * yRight;
	yUp = zLook * xRight - xLook * zRight;
	zUp = xLook * yRight - yLook * xRight;
	len = 1.0 / sqrtf (xUp*xUp + yUp*yUp + zUp*zUp);
	xUp *= len;
	yUp *= len;
	zUp *= len;

	/* hilite vectors */

	len = 1.0 / sqrtf (xl1*xl1 + yl1*yl1 + zl1*zl1);
	xl1 *= len;
	yl1 *= len;
	zl1 *= len;

#define THRESH2 0.1
	xHilite = xl1 + xLook;
	yHilite = yl1 + yLook;
	zHilite = zl1 + zLook;

	len = sqrtf (xHilite*xHilite + yHilite*yHilite + zHilite*zHilite);

	if (len>THRESH2)
	    {
		len = 1.0 / len;
		xHilite *= len;
		yHilite *= len;
		zHilite *= len;

		h->h.x1 =
		    twidth*4 + (xHilite*xRight +
				yHilite*yRight +
				zHilite*zRight)*twidth*2;

		h->h.y1 =
		    theight*4 + (xHilite*xUp +
				 yHilite*yUp +
				 zHilite*zUp)*theight*2;
	    }
	else
	    {
		h->h.x1 = twidth*2;
		h->h.y1 = theight*2;
	    }

	len = 1.0 / sqrtf (xl2*xl2 + yl2*yl2 + zl2*zl2);
	xl2 *= len;
	yl2 *= len;
	zl2 *= len;

	xHilite = xl2 + xLook;
	yHilite = yl2 + yLook;
	zHilite = zl2 + zLook;

	len = sqrtf (xHilite*xHilite + yHilite*yHilite + zHilite*zHilite);
	if (len>THRESH2)
	    {
		len = 1.0 / len;
		xHilite *= len;
		yHilite *= len;
		zHilite *= len;

		h->h.x2 = twidth*4 +
		    (xHilite*xRight + yHilite*yRight + zHilite*zRight)*twidth*2;

		h->h.y2 = theight*4 +
		    (xHilite*xUp + yHilite*yUp + zHilite*zUp)*theight*2;
	    }
	else
	    {
		h->h.x2 = twidth*2;
		h->h.y2 = theight*2;
	    }

	/* reflectance vectors = Up and Right */

	l->l[0].l.dir[0] = FTOFRAC8(xRight);
	l->l[0].l.dir[1] = FTOFRAC8(yRight);
	l->l[0].l.dir[2] = FTOFRAC8(zRight);
	l->l[1].l.dir[0] = FTOFRAC8(xUp);
	l->l[1].l.dir[1] = FTOFRAC8(yUp);
	l->l[1].l.dir[2] = FTOFRAC8(zUp);
	l->l[0].l.col[0] = 0x00;
	l->l[0].l.col[1] = 0x00;
	l->l[0].l.col[2] = 0x00;
	l->l[0].l.pad1 = 0x00;
	l->l[0].l.colc[0] = 0x00;
	l->l[0].l.colc[1] = 0x00;
	l->l[0].l.colc[2] = 0x00;
	l->l[0].l.pad2 = 0x00;
	l->l[1].l.col[0] = 0x00;
	l->l[1].l.col[1] = 0x80;
	l->l[1].l.col[2] = 0x00;
	l->l[1].l.pad1 = 0x00;
	l->l[1].l.colc[0] = 0x00;
	l->l[1].l.colc[1] = 0x80;
	l->l[1].l.colc[2] = 0x00;
	l->l[1].l.pad2 = 0x00;

	mf[0][0] = xRight;
	mf[1][0] = yRight;
	mf[2][0] = zRight;
	mf[3][0] = -(xEye * xRight + yEye * yRight + zEye * zRight);

	mf[0][1] = xUp;
	mf[1][1] = yUp;
	mf[2][1] = zUp;
	mf[3][1] = -(xEye * xUp + yEye * yUp + zEye * zUp);

	mf[0][2] = xLook;
	mf[1][2] = yLook;
	mf[2][2] = zLook;
	mf[3][2] = -(xEye * xLook + yEye * yLook + zEye * zLook);

	mf[0][3] = 0;
	mf[1][3] = 0;
	mf[2][3] = 0;
	mf[3][3] = 1;
}

void guLookAtHilite (Mtx *m, LookAt *l, Hilite *h,
		f32 xEye, f32 yEye, f32 zEye,
		f32 xAt,  f32 yAt,  f32 zAt,
		f32 xUp,  f32 yUp,  f32 zUp,
		f32 xl1,  f32 yl1,  f32 zl1,   /* light 1 direction */
		f32 xl2,  f32 yl2,  f32 zl2,   /* light 2 direction */
		s32 twidth, s32 theight)	     /* highlight txtr size*/
{
	Matrix	mf;

	guLookAtHiliteF(mf, l, h, xEye, yEye, zEye, xAt, yAt, zAt,
			xUp, yUp, zUp, xl1, yl1, zl1, xl2, yl2, zl2,
			twidth, theight);

	guMtxF2L(mf, m);
}
