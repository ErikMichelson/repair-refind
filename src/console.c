#include "console.h"

VOID print_colorized(UINT16 color, CHAR16 *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    uefi_call_wrapper(ST->ConOut->SetAttribute, 2, ST->ConOut, color);
    VPrint(fmt, args);
    va_end(args);
    uefi_call_wrapper(ST->ConOut->SetAttribute, 2, ST->ConOut, EFI_LIGHTGRAY);
}

VOID wait_for_keypress(VOID) {
    UINTN index;
    EFI_INPUT_KEY key;

    uefi_call_wrapper(ST->ConIn->Reset, 2, ST->ConIn, FALSE);
    uefi_call_wrapper(BS->WaitForEvent, 3, 1, &ST->ConIn->WaitForKey, &index);
    uefi_call_wrapper(ST->ConIn->ReadKeyStroke, 2, ST->ConIn, &key);
}
