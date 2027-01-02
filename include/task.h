#ifndef ODOMETROS_TASK_H
#define ODOMETROS_TASK_H

#include <stdint.h>

/** Lifecycle state stored in struct tcb::state. */
enum task_state {
    TASK_UNUSED = 0, /**< Slot is free and may be reused by task_create(). */
    TASK_READY,      /**< Eligible to run, waiting for the scheduler. */
    TASK_RUNNING,    /**< Currently selected by the scheduler. */
    TASK_BLOCKED     /**< Waiting on a delay or mutex. */
};

/** Privilege stored in struct tcb::priv and restored through mstatus.MPP. */
#define TASK_PRIV_U 0u
#define TASK_PRIV_M 3u

/**
 * Task control block.
 *
 * One slot exists per CONFIG_MAX_TASKS entry. sp points at the saved
 * trap_frame used by the context-switch assembly.
 */
struct tcb {
    uint32_t *sp;            /**< Saved stack pointer / trap frame address. */
    uint8_t *stack;          /**< Base of this task's static stack buffer. */
    void (*entry)(void *);   /**< Task entry function. */
    void *arg;               /**< Argument passed to entry in a0. */
    const char *name;        /**< Debug name; not copied. */
    uint32_t wake_tick;      /**< Tick at which a delayed task becomes ready. */
    uint8_t id;              /**< Index of this TCB in the task table. */
    uint8_t priority;        /**< Current priority, possibly boosted by a mutex. */
    uint8_t base_priority;   /**< Priority assigned at creation. */
    uint8_t state;           /**< One of enum task_state. */
    uint8_t priv;            /**< TASK_PRIV_U or TASK_PRIV_M. */
};

/**
 * @brief Mark every task slot unused and bind static stacks.
 *
 * Must be called once before task_create(). Does not start any task.
 */
void task_init(void);

/**
 * @brief Create a ready U-mode task in the first free slot.
 *
 * Builds an initial trap frame so the first switch enters entry(arg) in
 * user mode and returns through task_exit() if entry returns.
 *
 * @param name Debug name stored by pointer; the string must remain valid.
 * @param entry Task body. Called with arg as its only argument.
 * @param arg Opaque value passed to entry.
 * @param priority Scheduling priority. Higher numbers run first.
 * @return Task id in [0, CONFIG_MAX_TASKS) on success, or -1 if the table is full.
 */
int task_create(const char *name, void (*entry)(void *), void *arg, uint8_t priority);

/**
 * @brief Create a ready task with an explicit privilege.
 *
 * Used to start the machine-mode shell. Other tasks should use task_create().
 *
 * @param name Debug name stored by pointer; the string must remain valid.
 * @param entry Task body. Called with arg as its only argument.
 * @param arg Opaque value passed to entry.
 * @param priority Scheduling priority. Higher numbers run first.
 * @param priv TASK_PRIV_U or TASK_PRIV_M.
 * @return Task id in [0, CONFIG_MAX_TASKS) on success, or -1 if the table is full.
 */
int task_create_priv(const char *name, void (*entry)(void *), void *arg,
                     uint8_t priority, uint8_t priv);

/**
 * @brief Return the TCB of the currently running task.
 *
 * @return sched_current, or NULL before the scheduler has started.
 */
struct tcb *task_current(void);

/**
 * @brief Look up a task by id.
 *
 * @param id Task index previously returned by task_create().
 * @return Pointer to the TCB, or NULL if id is out of range.
 */
struct tcb *task_get(uint8_t id);

/**
 * @brief Terminate the current task and switch away.
 *
 * Marks the current TCB TASK_UNUSED, requests a reschedule, and traps with
 * ecall. Does not return. Also used as the return address of every task.
 */
void task_exit(void);

/**
 * @brief Give up the CPU so another ready task can run.
 *
 * Issues SYS_YIELD. The kernel marks a running caller TASK_READY and
 * switches if another task should run.
 */
void task_yield(void);

/**
 * @brief Sleep the current task for a number of kernel ticks.
 *
 * Thin wrapper around time_delay().
 *
 * @param ticks Number of ticks to wait. 0 yields.
 */
void task_delay(uint32_t ticks);

/**
 * @brief Return a short name for a task_state value.
 *
 * @param state One of enum task_state.
 * @return Static string such as "ready" or "blocked". Unknown values
 *         return "unknown".
 */
const char *task_state_name(uint8_t state);

/**
 * @brief Return "M" or "U" for a task privilege value.
 *
 * @param priv TASK_PRIV_M or TASK_PRIV_U.
 * @return Static string "M" or "U".
 */
const char *task_priv_name(uint8_t priv);

/**
 * @brief Stop a task that is not the caller.
 *
 * Idle cannot be killed. If the target is the current task, this behaves
 * like task_exit(). Otherwise the slot is marked unused and a reschedule
 * is requested.
 *
 * @param id Task index returned by task_create().
 * @return 0 on success, or -1 if the id is invalid or names idle.
 */
int task_kill(uint8_t id);

/**
 * @brief Find a live task by name.
 *
 * @param name Task name to search for. Must not be NULL.
 * @return Matching TCB, or NULL if no live task has that name.
 */
struct tcb *task_find(const char *name);

/**
 * @brief Mark the current U-mode task unused after a fault.
 *
 * Idle is left alive. The scheduler is asked to pick another task.
 * Defined for the trap handler; not a syscall.
 */
void task_fault_kill(void);

/**
 * @brief Kernel-side yield used by the syscall handler.
 */
void task_yield_now(void);

/**
 * @brief Kernel-side exit used by the syscall handler.
 */
void task_exit_now(void);

#endif
