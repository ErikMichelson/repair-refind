#include <efi.h>
#include <efilib.h>
#include "crc32.h"
#include "console.h"
#include "filesystem.h"

#define PROGRAM_VERSION   L"1.0"
#define PROGRAM_SOURCE    L"https://github.com/ErikMichelson/repair-refind"

EFI_STATUS EFIAPI efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable) {
    EFI_STATUS status;
    EFI_LOADED_IMAGE_PROTOCOL *loadedImage = NULL;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *fileSystem = NULL;
    EFI_FILE_PROTOCOL *root = NULL;

    InitializeLib(ImageHandle, SystemTable);
    init_crc32_table();

    uefi_call_wrapper(ST->ConOut->ClearScreen, 1, ST->ConOut);

    print_colorized(COLOR_INFO, L"\n");
    print_colorized(COLOR_INFO, L"rEFInd Bootloader Repair Tool %s\n", PROGRAM_VERSION);
#ifdef DEBUG_BUILD
    print_colorized(COLOR_DEBUG, L"*** DEBUG BUILD ***\n");
#endif
    print_colorized(COLOR_INFO, L"Written by Erik Michelson\n");
    print_colorized(COLOR_INFO, L"Licensed under GPL 3.0\n");
    print_colorized(COLOR_INFO, L"Source code: %s\n", PROGRAM_SOURCE);
    print_colorized(COLOR_INFO, L"===========================================================\n\n");

    print_colorized(COLOR_INFO, L"[1/4] Getting device handle...\n");
    DEBUG_PRINT(L"Calling HandleProtocol for LoadedImage, ImageHandle=%p\n", ImageHandle);
    status = uefi_call_wrapper(BS->HandleProtocol, 3, ImageHandle, &gEfiLoadedImageProtocolGuid, (VOID**)&loadedImage);
    DEBUG_PRINT(L"HandleProtocol returned status=%r, loadedImage=%p\n", status, loadedImage);
    if (EFI_ERROR(status)) {
        print_colorized(COLOR_ERROR, L"Failed to get LoadedImageProtocol: %r\n", status);
        goto error;
    }
    print_colorized(COLOR_SUCCESS, L"  Device handle obtained\n\n");

    print_colorized(COLOR_INFO, L"[2/4] Opening ESP file system...\n");
    DEBUG_PRINT(L"DeviceHandle=%p\n", loadedImage->DeviceHandle);
    status = uefi_call_wrapper(BS->HandleProtocol, 3, loadedImage->DeviceHandle, &gEfiSimpleFileSystemProtocolGuid, (VOID**)&fileSystem);
    DEBUG_PRINT(L"SimpleFileSystemProtocol status=%r, fileSystem=%p\n", status, fileSystem);
    if (EFI_ERROR(status)) {
        print_colorized(COLOR_ERROR, L"Failed to get SimpleFileSystemProtocol: %r\n", status);
        goto error;
    }

    status = uefi_call_wrapper(fileSystem->OpenVolume, 2, fileSystem, &root);
    DEBUG_PRINT(L"OpenVolume status=%r, root=%p\n", status, root);
    if (EFI_ERROR(status)) {
        print_colorized(COLOR_ERROR, L"Failed to open volume: %r\n", status);
        goto error;
    }
    print_colorized(COLOR_SUCCESS, L"  ESP mounted successfully\n\n");


    UINT32 crc_bootmgfw = 0, crc_refind = 0;
    EFI_STATUS hash1 = compute_crc32_from_file(root, L"\\EFI\\Microsoft\\Boot\\bootmgfw.efi", &crc_bootmgfw);
    DEBUG_PRINT(L"compute_crc32_from_file bootmgfw.efi status=%r", hash1);
    EFI_STATUS hash2 = compute_crc32_from_file(root, L"\\EFI\\backup\\refind_x64.efi", &crc_refind);
    DEBUG_PRINT(L"compute_crc32_from_file refind_x64.efi status=%r", hash2);
    if (!EFI_ERROR(hash1) && !EFI_ERROR(hash2)) {
        print_colorized(COLOR_INFO, L"  File hashes:\n");
        print_colorized(COLOR_INFO, L"    bootmgfw.efi CRC32: %08X\n", crc_bootmgfw);
        print_colorized(COLOR_INFO, L"    refind_x64.efi CRC32: %08X\n\n", crc_refind);
        if (crc_bootmgfw == crc_refind) {
            print_colorized(COLOR_SUCCESS, L"  No repair needed: bootmgfw.efi matches backup rEFInd.\n");
            goto done;
        } else {
            print_colorized(COLOR_INFO, L"  File hashes differ, proceeding with repair...\n\n");
        }
    } else {
        print_colorized(COLOR_WARN, L"  Warning: Unable to compute file hashes, proceeding with repair...\n\n");
    }

    print_colorized(COLOR_INFO, L"[3/4] Renaming Windows bootloader...\n");
    print_colorized(COLOR_INFO, L"  Source: \\EFI\\Microsoft\\Boot\\bootmgfw.efi\n");
    print_colorized(COLOR_INFO, L"  Target: \\EFI\\Microsoft\\Boot\\bootmgfw-win.efi\n");
    status = rename_file(root, L"\\EFI\\Microsoft\\Boot\\bootmgfw.efi", L"\\EFI\\Microsoft\\Boot\\bootmgfw-win.efi");
    DEBUG_PRINT(L"rename_file returned status=%r\n", status);
    if (EFI_ERROR(status)) {
        print_colorized(COLOR_ERROR, L"  Rename operation failed: %r\n", status);
        print_colorized(COLOR_WARN, L"  The bootloader may already be in the correct state.\n");
        goto done;
    }
    Print(L"\n");

    print_colorized(COLOR_INFO, L"[4/4] Restoring rEFInd bootloader...\n");
    print_colorized(COLOR_INFO, L"  Source: \\EFI\\backup\\refind_x64.efi\n");
    print_colorized(COLOR_INFO, L"  Target: \\EFI\\Microsoft\\Boot\\bootmgfw.efi\n");

    status = copy_file(root, L"\\EFI\\backup\\refind_x64.efi", L"\\EFI\\Microsoft\\Boot\\bootmgfw.efi");
    DEBUG_PRINT(L"copy_file returned status=%r\n", status);
    if (EFI_ERROR(status)) {
        print_colorized(COLOR_ERROR, L"Copy operation failed: %r\n", status);
        print_colorized(COLOR_ERROR, L"Make sure \\EFI\\backup\\refind_x64.efi exists!\n");
        goto error;
    }

done:
    DEBUG_PRINT(L"Reached done label\n");
    if (root) {
        DEBUG_PRINT(L"Closing root file handle...\n");
        uefi_call_wrapper(root->Close, 1, root);
    }

    Print(L"\n");
    print_colorized(COLOR_SUCCESS, L"----------------------------------------\n");
    print_colorized(COLOR_SUCCESS, L"  Repair completed successfully!\n");
    print_colorized(COLOR_SUCCESS, L"----------------------------------------\n\n");

    print_colorized(COLOR_INFO, L"System will reboot in 5 seconds...\n");
    print_colorized(COLOR_INFO, L"Press any key to reboot immediately.\n");

    // Wait 5 seconds or until keypress
    EFI_STATUS stallStatus = uefi_call_wrapper(BS->Stall, 1, 5 * 1000 * 1000);
    if (EFI_ERROR(stallStatus)) {
        print_colorized(COLOR_WARN, L"Warning: Stall failed: %r\n", stallStatus);
    }

    print_colorized(COLOR_INFO, L"\nRebooting system...\n");
    uefi_call_wrapper(RT->ResetSystem, 4, EfiResetCold, EFI_SUCCESS, 0, NULL);

    return EFI_SUCCESS;

error:
    DEBUG_PRINT(L"Reached error label\n");
    if (root) {
        DEBUG_PRINT(L"Closing root file handle...\n");
        uefi_call_wrapper(root->Close, 1, root);
    }

    Print(L"\n");
    print_colorized(COLOR_ERROR, L"----------------------------------------\n");
    print_colorized(COLOR_ERROR, L"  Repair failed!\n");
    print_colorized(COLOR_ERROR, L"----------------------------------------\n\n");
    print_colorized(COLOR_INFO, L"Press any key to exit...\n");

    wait_for_keypress();

    return status;
}
