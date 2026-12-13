#pragma once

#define _ADD(L, R) Op(ADD, (L), (R))
#define _SUB(L, R) Op(SUB, (L), (R))
#define _MUL(L, R) Op(MUL, (L), (R))
#define _DIV(L, R) Op(DIV, (L), (R))
#define _SIN(L)    Op(SIN, (L), NULL)
#define _COS(L)    Op(COS, (L), NULL)
#define _TG(L)    Op(TG,  (L), NULL)
#define _POW(L, R) Op(POW, (L), (R))
#define _LOG(L, R) Op(LOG, (L), (R))
#define _LN(L)  Op(LN, (L), NULL)

#define _CONST(N) Num(N)
#define _VAR(N) Var(N)

//#define _DL Diff(node->left, var)
//#define _DR Diff(node->right, var)

#define _C(L) Copy(L)
#define _DIFF(L) MakeDiff(L)
