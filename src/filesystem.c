#include "filesystem.h"

EFI_STATUS copy_file(EFI_FILE_PROTOCOL *root, CHAR16 *srcPath, CHAR16 *dstPath) {
    EFI_STATUS status;
    EFI_FILE_PROTOCOL *srcFile = NULL;
    EFI_FILE_PROTOCOL *dstFile = NULL;
    UINT8 *buffer = NULL;
    UINTN bufferSize;
    EFI_FILE_INFO *fileInfo = NULL;
    UINTN fileInfoSize = 0;

    status = uefi_call_wrapper(root->Open, 5, root, &srcFile, srcPath, EFI_FILE_MODE_READ, 0);
    if (EFI_ERROR(status)) {
        print_colorized(COLOR_ERROR, L"Failed to open source file: %r\n", status);
        return status;
    }

    status = uefi_call_wrapper(srcFile->GetInfo, 4, srcFile, &gEfiFileInfoGuid, &fileInfoSize, NULL);
    if (status != EFI_BUFFER_TOO_SMALL) {
        print_colorized(COLOR_ERROR, L"Failed to get file info size: %r\n", status);
        uefi_call_wrapper(srcFile->Close, 1, srcFile);
        return status;
    }

    fileInfo = AllocatePool(fileInfoSize);
    if (!fileInfo) {
        print_colorized(COLOR_ERROR, L"Failed to allocate memory for file info\n");
        uefi_call_wrapper(srcFile->Close, 1, srcFile);
        return EFI_OUT_OF_RESOURCES;
    }

    status = uefi_call_wrapper(srcFile->GetInfo, 4, srcFile, &gEfiFileInfoGuid, &fileInfoSize, fileInfo);
    if (EFI_ERROR(status)) {
        print_colorized(COLOR_ERROR, L"Failed to get file info: %r\n", status);
        FreePool(fileInfo);
        uefi_call_wrapper(srcFile->Close, 1, srcFile);
        return status;
    }

    bufferSize = fileInfo->FileSize;
    print_colorized(COLOR_INFO, L"  File size: %llu bytes\n", (UINT64)bufferSize);

    buffer = AllocatePool(bufferSize);
    if (!buffer) {
        print_colorized(COLOR_ERROR, L"Failed to allocate buffer\n");
        FreePool(fileInfo);
        uefi_call_wrapper(srcFile->Close, 1, srcFile);
        return EFI_OUT_OF_RESOURCES;
    }

    status = uefi_call_wrapper(srcFile->Read, 3, srcFile, &bufferSize, buffer);
    if (EFI_ERROR(status)) {
        print_colorized(COLOR_ERROR, L"Failed to read source file: %r\n", status);
        FreePool(buffer);
        FreePool(fileInfo);
        uefi_call_wrapper(srcFile->Close, 1, srcFile);
        return status;
    }

    uefi_call_wrapper(srcFile->Close, 1, srcFile);
    print_colorized(COLOR_SUCCESS, L"  Read %d bytes from source\n", bufferSize);

    status = uefi_call_wrapper(root->Open, 5, root, &dstFile, dstPath, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE, 0);
    if (EFI_ERROR(status)) {
        print_colorized(COLOR_ERROR, L"Failed to create destination file: %r\n", status);
        FreePool(buffer);
        FreePool(fileInfo);
        return status;
    }

    status = uefi_call_wrapper(dstFile->Write, 3, dstFile, &bufferSize, buffer);
    if (EFI_ERROR(status)) {
        print_colorized(COLOR_ERROR, L"Failed to write to destination: %r\n", status);
        uefi_call_wrapper(dstFile->Close, 1, dstFile);
        FreePool(buffer);
        FreePool(fileInfo);
        return status;
    }

    uefi_call_wrapper(dstFile->Flush, 1, dstFile);
    uefi_call_wrapper(dstFile->Close, 1, dstFile);

    print_colorized(COLOR_SUCCESS, L"  Wrote %d bytes to destination\n", bufferSize);

    FreePool(buffer);
    FreePool(fileInfo);

    return EFI_SUCCESS;
}

EFI_STATUS rename_file(EFI_FILE_PROTOCOL *root, CHAR16 *oldPath, CHAR16 *newPath) {
    EFI_STATUS status;
    EFI_FILE_PROTOCOL *srcFile = NULL;
    EFI_FILE_PROTOCOL *dstFile = NULL;
    EFI_FILE_INFO *fileInfo = NULL;
    UINTN fileInfoSize = 0;
    UINT8 *buffer = NULL;
    UINTN bufferSize = 0;

    // Open source file
    status = uefi_call_wrapper(root->Open, 5, root, &srcFile, oldPath, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE, 0);
    if (EFI_ERROR(status)) {
        print_colorized(COLOR_ERROR, L"Failed to open file for rename: %r\n", status);
        if (srcFile) uefi_call_wrapper(srcFile->Close, 1, srcFile);
        return status;
    }

    // Get file info size
    status = uefi_call_wrapper(srcFile->GetInfo, 4, srcFile, &gEfiFileInfoGuid, &fileInfoSize, NULL);
    if (status != EFI_BUFFER_TOO_SMALL) {
        print_colorized(COLOR_ERROR, L"Failed to get file info size: %r\n", status);
        uefi_call_wrapper(srcFile->Close, 1, srcFile);
        return status;
    }
    fileInfo = AllocatePool(fileInfoSize);
    if (!fileInfo) {
        print_colorized(COLOR_ERROR, L"Failed to allocate memory\n");
        uefi_call_wrapper(srcFile->Close, 1, srcFile);
        return EFI_OUT_OF_RESOURCES;
    }
    status = uefi_call_wrapper(srcFile->GetInfo, 4, srcFile, &gEfiFileInfoGuid, &fileInfoSize, fileInfo);
    if (EFI_ERROR(status)) {
        print_colorized(COLOR_ERROR, L"Failed to get file info: %r\n", status);
        FreePool(fileInfo);
        uefi_call_wrapper(srcFile->Close, 1, srcFile);
        return status;
    }
    bufferSize = fileInfo->FileSize;
    buffer = AllocatePool(bufferSize);
    if (!buffer) {
        print_colorized(COLOR_ERROR, L"Failed to allocate buffer\n");
        FreePool(fileInfo);
        uefi_call_wrapper(srcFile->Close, 1, srcFile);
        return EFI_OUT_OF_RESOURCES;
    }
    // Read file content
    status = uefi_call_wrapper(srcFile->Read, 3, srcFile, &bufferSize, buffer);
    if (EFI_ERROR(status)) {
        print_colorized(COLOR_ERROR, L"Failed to read file: %r\n", status);
        FreePool(buffer);
        FreePool(fileInfo);
        uefi_call_wrapper(srcFile->Close, 1, srcFile);
        return status;
    }
    // Create destination file
    status = uefi_call_wrapper(root->Open, 5, root, &dstFile, newPath, EFI_FILE_MODE_CREATE | EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE, 0);
    if (EFI_ERROR(status)) {
        print_colorized(COLOR_ERROR, L"Failed to create destination file: %r\n", status);
        FreePool(buffer);
        FreePool(fileInfo);
        uefi_call_wrapper(srcFile->Close, 1, srcFile);
        return status;
    }
    // Write content to destination
    UINTN writeSize = bufferSize;
    status = uefi_call_wrapper(dstFile->Write, 3, dstFile, &writeSize, buffer);
    if (EFI_ERROR(status) || writeSize != bufferSize) {
        print_colorized(COLOR_ERROR, L"Failed to write to destination: %r\n", status);
        uefi_call_wrapper(dstFile->Close, 1, dstFile);
        FreePool(buffer);
        FreePool(fileInfo);
        uefi_call_wrapper(srcFile->Close, 1, srcFile);
        return status;
    }
    uefi_call_wrapper(dstFile->Close, 1, dstFile);
    FreePool(buffer);
    FreePool(fileInfo);

    // Delete the original file only if copy succeeded
    status = uefi_call_wrapper(srcFile->Delete, 1, srcFile);
    if (EFI_ERROR(status)) {
        print_colorized(COLOR_WARN, L"Warning: failed to delete original after copy: %r\n", status);
        return status;
    }

    print_colorized(COLOR_SUCCESS, L"Renamed successfully\n");
    return EFI_SUCCESS;
}
