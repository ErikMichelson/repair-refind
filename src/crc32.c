#include "crc32.h"

static UINT32 crc32_table[256];

void init_crc32_table(void) {
    UINT32 poly = 0xEDB88320;
    for (UINT32 i = 0; i < 256; i++) {
        UINT32 crc = i;
        for (UINT32 j = 0; j < 8; j++) {
            if (crc & 1)
                crc = (crc >> 1) ^ poly;
            else
                crc >>= 1;
        }
        crc32_table[i] = crc;
    }
}

UINT32 compute_crc32(const UINT8 *buf, UINTN len) {
    UINT32 crc = 0xFFFFFFFF;
    for (UINTN i = 0; i < len; i++) {
        crc = (crc >> 8) ^ crc32_table[(crc ^ buf[i]) & 0xFF];
    }
    return crc ^ 0xFFFFFFFF;
}

EFI_STATUS compute_crc32_from_file(EFI_FILE_PROTOCOL *root, CHAR16 *path, UINT32 *out_crc) {
    EFI_STATUS status;
    EFI_FILE_PROTOCOL *file = NULL;
    EFI_FILE_INFO *fileInfo = NULL;
    UINTN fileInfoSize = 0;
    UINT8 *buffer = NULL;
    UINTN bufferSize;
    *out_crc = 0;

    status = uefi_call_wrapper(root->Open, 5, root, &file, path, EFI_FILE_MODE_READ, 0);
    if (EFI_ERROR(status)) {
        return status;
    }

    status = uefi_call_wrapper(file->GetInfo, 4, file, &gEfiFileInfoGuid, &fileInfoSize, NULL);
    if (status != EFI_BUFFER_TOO_SMALL) {
        uefi_call_wrapper(file->Close, 1, file);
        return status;
    }

    fileInfo = AllocatePool(fileInfoSize);
    if (!fileInfo) {
        uefi_call_wrapper(file->Close, 1, file);
        return EFI_OUT_OF_RESOURCES;
    }

    status = uefi_call_wrapper(file->GetInfo, 4, file, &gEfiFileInfoGuid, &fileInfoSize, fileInfo);
    if (EFI_ERROR(status)) {
        FreePool(fileInfo);
        uefi_call_wrapper(file->Close, 1, file);
        return status;
    }

    bufferSize = fileInfo->FileSize;
    buffer = AllocatePool(bufferSize);
    if (!buffer) {
        FreePool(fileInfo);
        uefi_call_wrapper(file->Close, 1, file);
        return EFI_OUT_OF_RESOURCES;
    }

    status = uefi_call_wrapper(file->Read, 3, file, &bufferSize, buffer);
    if (EFI_ERROR(status)) {
        FreePool(buffer);
        FreePool(fileInfo);
        uefi_call_wrapper(file->Close, 1, file);
        return status;
    }

    *out_crc = compute_crc32(buffer, bufferSize);
    FreePool(buffer);
    FreePool(fileInfo);
    uefi_call_wrapper(file->Close, 1, file);
    return EFI_SUCCESS;
}
