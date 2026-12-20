#ifndef SM_CONFIG_H
#define SM_CONFIG_H

#ifndef SM_EVENT_QUEUE_SIZE
#define SM_EVENT_QUEUE_SIZE          (8U)
#endif

/* Minimum valid project configuration; increase these for the application FSM. */
#ifndef SM_STATE_COUNT
#define SM_STATE_COUNT               (1U)
#endif

#ifndef SM_EVENT_COUNT
#define SM_EVENT_COUNT               (1U)
#endif

#ifndef SM_MAX_EVENTS_PER_PROCESS
#define SM_MAX_EVENTS_PER_PROCESS    (1U)
#endif

#ifndef SM_MAX_TRANSITIONS
#define SM_MAX_TRANSITIONS           (1U)
#endif

#ifndef SM_FEATURE_MAX_TIME_EVENTS
#define SM_FEATURE_MAX_TIME_EVENTS   (1U)
#endif

/* =============================================================================
 * ERROR HANDLING CONFIGURATION
 * ===========================================================================*/

/**
 * @brief Size of circular error history buffer
 *
 * Must be > 0 and <= 255. Each entry is ~16 bytes (SM_ErrorInfo_t).
 */
#ifndef SM_ERROR_HISTORY_SIZE
#define SM_ERROR_HISTORY_SIZE        (8U)
#endif


/**
 * @brief Maximum recovery attempts before escalation to critical
 */
#ifndef SM_ERROR_MAX_RECOVERY
#define SM_ERROR_MAX_RECOVERY        (3U)
#endif

/* =============================================================================
 * STATE HISTORY CONFIGURATION
 * ===========================================================================*/

/**
 * @brief Depth of state history ring buffer
 *
 * Stores the last N state transitions for debugging.
 */
#ifndef SM_STATE_HISTORY_DEPTH
#define SM_STATE_HISTORY_DEPTH       (4U)
#endif


/* =============================================================================
 * DEBUG CONFIGURATION
 * ===========================================================================*/

/**
 * @brief Debug verbosity level (compile-time)
 *
 * 0 = off (all debug compiled out)
 * 1 = error only
 * 2 = error + warn
 * 3 = error + warn + info
 * 4 = all (error + warn + info + verbose)
 */
#ifndef SM_DEBUG_LEVEL
#define SM_DEBUG_LEVEL               (4U)
#endif

/**
 * @brief Debug output buffer size (bytes)
 *
 * Must be >= SM_DEBUG_MSG_MAX_LEN.
 */
#ifndef SM_DEBUG_BUFFER_SIZE
#define SM_DEBUG_BUFFER_SIZE         (256U)
#endif

/**
 * @brief Maximum single debug message length (bytes)
 */
#ifndef SM_DEBUG_MSG_MAX_LEN
#define SM_DEBUG_MSG_MAX_LEN         (128U)
#endif

/* =============================================================================
 * FEATURE FLAGS
 * ===========================================================================*/

/**
 * @brief Enable hierarchical state machine (HSM) support
 *
 * When 0 (default): flat FSM, no parent field in state descriptors.
 * When 1: each SM_StateDesc_t has a parent field for nested states.
 */
#ifndef SM_FEATURE_HSM
#define SM_FEATURE_HSM               (0U)
#endif

/**
 * @brief Enable runtime transition table modification
 *
 * When 0 (default): only const flash transition table is used.
 * When 1: SM_AddTransition() API is available for runtime additions.
 */
#ifndef SM_FEATURE_RUNTIME_TRANSITIONS
#define SM_FEATURE_RUNTIME_TRANSITIONS (0U)
#endif

/**
 * @brief Enable statistics collection
 *
 * When 0 (default): no statistics overhead.
 * When 1: transition counts, event counts, timeout counts tracked.
 */
#ifndef SM_FEATURE_STATISTICS
#define SM_FEATURE_STATISTICS        (0U)
#endif

/**
 * @brief Enable debug output subsystem
 *
 * When 0: all SM_Debug_* functions become no-ops, zero code/RAM overhead.
 * When 1 (default): debug output enabled at level set by SM_DEBUG_LEVEL.
 */
#ifndef SM_FEATURE_DEBUG
#define SM_FEATURE_DEBUG             (1U)
#endif

/**
 * @brief Enable runtime assertions
 *
 * When 0: SM_ASSERT() compiles to ((void)0).
 * When 1 (default): SM_ASSERT() calls SM_Platform_Assert() on failure.
 */
#ifndef SM_FEATURE_ASSERT
#define SM_FEATURE_ASSERT            (1U)
#endif

/**
 * @brief Enable time event subsystem
 *
 * When 0: time event code compiles out, no RAM overhead.
 * When 1 (default): SM_TimeEvt_* APIs available, linked-list per instance.
 */
#ifndef SM_FEATURE_TIME_EVENTS
#define SM_FEATURE_TIME_EVENTS       (1U)
#endif

/**
 * @brief Enable deferred event subsystem
 *
 * When 0 (default): deferred event queue not allocated, APIs compile out.
 * When 1: SM_DeferEvent / SM_RecallEvent / SM_FlushDeferred available.
 */
#ifndef SM_FEATURE_DEFER
#define SM_FEATURE_DEFER             (0U)
#endif

/**
 * @brief Size of the deferred event ring buffer
 *
 * Only used when SM_FEATURE_DEFER == 1. Each slot is 8 bytes (SM_EventItem_t).
 */
#ifndef SM_DEFER_QUEUE_SIZE
#define SM_DEFER_QUEUE_SIZE          (4U)
#endif

/**
 * @brief Maximum HSM nesting depth
 *
 * Only used when SM_FEATURE_HSM == 1. Bounds parent-chain traversal when
 * resolving transitions (parent fallback); full LCA entry/exit chains are not
 * implemented — see `sm_find_transition_hsm` in sm_engine.c.
 */
#ifndef SM_HSM_MAX_DEPTH
#define SM_HSM_MAX_DEPTH             (6U)
#endif



#endif 