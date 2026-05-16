/* kernel/tk/tk_sched.c — M5 cooperative scheduler (knl_dispatch + TK2 API) */

#include <stdint.h>
#include <tk/tk_m5_api.h>
#include "cpu_attr.h"

extern uint64_t knl_task_start_frame(uint64_t stack_top, void (*entry)(void));
extern void knl_dispatch(TSKCTXB *cur, TSKCTXB *nxt);

#define TK_MAX_TASKS  8
#define TK_STACK_DEF  4096u

typedef enum {
    TK_ST_FREE = 0,
    TK_ST_DORMANT,
    TK_ST_READY,
    TK_ST_RUNNING
} tk_state_t;

typedef struct {
    ID         id;
    tk_state_t state;
    TSKCTXB    ctx;
    FP         entry;
    void      *exinf;
    INT        stacd;
    uint8_t   *stack;
    uint32_t   stack_sz;
} tk_task_t;

static tk_task_t g_tasks[TK_MAX_TASKS];
static ID        g_next_id = 1;
static TSKCTXB   g_idle_ctx;
static tk_task_t *g_current;

static uint8_t g_stack_pool[TK_MAX_TASKS][TK_STACK_DEF] __attribute__((aligned(16)));

static void tk_sched_resched(void);

static tk_task_t *tk_find(ID id)
{
    unsigned int i;

    for (i = 0; i < TK_MAX_TASKS; i++) {
        if (g_tasks[i].state != TK_ST_FREE && g_tasks[i].id == id) {
            return &g_tasks[i];
        }
    }
    return 0;
}

static tk_task_t *tk_pick_next(void)
{
    unsigned int i, start = 0;

    if (g_current != 0) {
        start = (unsigned int)(g_current - g_tasks) + 1u;
    }
    for (i = 0; i < TK_MAX_TASKS; i++) {
        unsigned int idx = (start + i) % TK_MAX_TASKS;

        if (g_tasks[idx].state == TK_ST_READY) {
            return &g_tasks[idx];
        }
    }
    return 0;
}

void tk_dispatch_start(void)
{
    if (g_current != 0) {
        return;
    }
    tk_sched_resched();
}

static void tk_sched_resched(void)
{
    tk_task_t *prev = g_current;
    tk_task_t *next;

    if (prev != 0 && prev->state == TK_ST_RUNNING) {
        prev->state = TK_ST_READY;
    }

    next = tk_pick_next();
    if (next == 0) {
        if (prev != 0) {
            knl_dispatch(&prev->ctx, &g_idle_ctx);
        }
        g_current = 0;
        return;
    }

    next->state = TK_ST_RUNNING;
    g_current = next;
    if (prev != 0) {
        knl_dispatch(&prev->ctx, &next->ctx);
        g_current = prev;
    } else {
        knl_dispatch(&g_idle_ctx, &next->ctx);
        g_current = 0;
    }
}

static void tk_task_exit(void)
{
    tk_task_t *ex;
    tk_task_t *next;

    ex = g_current;
    if (ex == 0) {
        for (;;) {
            asm volatile("wfi");
        }
    }
    ex->state = TK_ST_FREE;
    ex->id = 0;
    g_current = 0;

    next = tk_pick_next();
    if (next != 0) {
        next->state = TK_ST_RUNNING;
        g_current = next;
        knl_dispatch(&ex->ctx, &next->ctx);
    } else {
        knl_dispatch(&ex->ctx, &g_idle_ctx);
    }
    for (;;) {
        asm volatile("wfi");
    }
}

static void tk_task_trampoline(void)
{
    FP fn;
    void *exinf;
    INT stacd;
    tk_task_t *self = g_current;

    if (self == 0) {
        tk_task_exit();
    }
    fn = self->entry;
    exinf = self->exinf;
    stacd = self->stacd;
    (void)exinf;
    (void)stacd;
    if (fn) {
        fn();
    }
    tk_task_exit();
}

ID tk_cre_tsk(CONST T_CTSK *pk)
{
    unsigned int i;
    tk_task_t *t;
    uint64_t frame;
    uint32_t stksz;

    if (pk == 0 || pk->task == 0) {
        return E_PAR;
    }
    for (i = 0; i < TK_MAX_TASKS; i++) {
        if (g_tasks[i].state == TK_ST_FREE) {
            t = &g_tasks[i];
            stksz = (pk->stksz > 0) ? (uint32_t)pk->stksz : TK_STACK_DEF;
            if (stksz > TK_STACK_DEF) {
                return E_PAR;
            }
            t->id = g_next_id++;
            t->state = TK_ST_DORMANT;
            t->entry = pk->task;
            t->exinf = pk->exinf;
            t->stacd = 0;
            t->stack = g_stack_pool[i];
            t->stack_sz = stksz;
            frame = knl_task_start_frame(
                (uint64_t)(uintptr_t)(t->stack + stksz),
                tk_task_trampoline);
            t->ctx.sp = frame;
            return t->id;
        }
    }
    return E_LIMIT;
}

ER tk_sta_tsk(ID tskid, INT stacd)
{
    tk_task_t *t = tk_find(tskid);

    if (t == 0) {
        return E_NOEXS;
    }
    if (t->state != TK_ST_DORMANT) {
        return E_OBJ;
    }
    t->stacd = stacd;
    t->state = TK_ST_READY;
    return E_OK;
}

ER tk_rot_rdq(PRI tskpri)
{
    (void)tskpri;
    if (g_current == 0) {
        return E_CTX;
    }
    tk_sched_resched();
    return E_OK;
}

void tk_ext_tsk(void)
{
    tk_task_exit();
}

/* ---- mutex stubs (Stage-1 parity with bfree test) ---- */
#define TK_MAX_MTX 4

typedef struct {
    ID id;
    int locked;
} tk_mtx_t;

static tk_mtx_t g_mtxs[TK_MAX_MTX];
static ID g_next_mtx = 1;

ID tk_cre_mtx(CONST T_MTXCB *pk)
{
    unsigned int i;

    (void)pk;
    for (i = 0; i < TK_MAX_MTX; i++) {
        if (g_mtxs[i].id == 0) {
            g_mtxs[i].id = g_next_mtx++;
            g_mtxs[i].locked = 0;
            return g_mtxs[i].id;
        }
    }
    return E_LIMIT;
}

static tk_mtx_t *mtx_find(ID id)
{
    unsigned int i;

    for (i = 0; i < TK_MAX_MTX; i++) {
        if (g_mtxs[i].id == id) {
            return &g_mtxs[i];
        }
    }
    return 0;
}

ER tk_loc_mtx(ID mtxid)
{
    tk_mtx_t *m = mtx_find(mtxid);

    if (m == 0) {
        return E_NOEXS;
    }
    m->locked = 1;
    return E_OK;
}

ER tk_unl_mtx(ID mtxid)
{
    tk_mtx_t *m = mtx_find(mtxid);

    if (m == 0) {
        return E_NOEXS;
    }
    m->locked = 0;
    return E_OK;
}
