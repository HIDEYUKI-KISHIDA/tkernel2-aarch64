#ifndef _CPU_INSN_
#define _CPU_INSN_

#include <tk/typedef.h>
#include <sys/sysinfo.h>

#define VECNO_DEFAULT   EIT_DEFAULT

typedef struct monhdr {
    FP default_hdr;
} MONHDR;

IMPORT MONHDR SaveMonHdr;

Inline void define_inthdr(INT vecno, FP inthdr)
{
    (void)vecno;
    (void)inthdr;
}

Inline BOOL isTaskIndependent(void)
{
    return (SCInfo.taskindp > 0) ? TRUE : FALSE;
}

Inline void EnterTaskIndependent(void)
{
    SCInfo.taskindp++;
}

Inline void LeaveTaskIndependent(void)
{
    SCInfo.taskindp--;
}

Inline UINT disint(void)
{
    UINT daif;
    asm volatile("mrs %0, daif" : "=r"(daif));
    asm volatile("msr daifset, #0x3");
    return daif;
}

Inline void enaint(UINT daif)
{
    asm volatile("msr daif, %0" :: "r"(daif));
}

Inline BOOL isDI(UINT daif)
{
    return ((daif & 0xC0) != 0) ? TRUE : FALSE;
}

#endif
