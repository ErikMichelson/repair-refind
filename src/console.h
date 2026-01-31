#ifndef CONSOLE_H
#define CONSOLE_H

#include <efi.h>
#include <efilib.h>

#define COLOR_INFO    EFI_LIGHTCYAN
#define COLOR_SUCCESS EFI_LIGHTGREEN
#define COLOR_ERROR   EFI_LIGHTRED
#define COLOR_WARN    EFI_YELLOW
#define COLOR_DEBUG   EFI_LIGHTMAGENTA

/**
 * Print colorized text to the console.
 *
 * @param color EFI text color attribute
 * @param fmt Format string
 * ... Additional arguments for format string
 */
VOID print_colorized(UINT16 color, CHAR16 *fmt, ...);

/**
 * Waits for a keypress.
 */
VOID wait_for_keypress(VOID);

/**
 * Debug print macro - only prints when DEBUG_BUILD is defined
 */
#ifdef DEBUG_BUILD
#define DEBUG_PRINT(fmt, ...) print_colorized(COLOR_DEBUG, L"[DEBUG] " fmt, ##__VA_ARGS__)
#else
#define DEBUG_PRINT(fmt, ...) ((void)0)
#endif

#endif // CONSOLE_H
