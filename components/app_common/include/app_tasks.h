#pragma once

// =========================================================================
// Task Priorities (App band: 2 - 10; higher number = higher priority)
// =========================================================================
#define APP_PRIORITY_TELEMETRY  (5) // periodic sensor polling

// =========================================================================
// Task Stack Sizes (in BYTES — ESP-IDF FreeRTOS uses bytes, not words)
// =========================================================================
#define APP_STACK_TELEMETRY     (3072) // 3Kb