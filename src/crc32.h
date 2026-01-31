#ifndef CRC32_H
#define CRC32_H

#include <efi.h>
#include <efilib.h>

/**
 * Initializes the CRC32 lookup table.
 * Must be called before using compute_crc32 or compute_crc32_from_file.
 */
void init_crc32_table(void);

/**
 * Computes the CRC32 of a buffer.
 *
 * @param buf Pointer to the buffer.
 * @param len Length of the buffer.
 * @return UINT32 CRC32 hash.
 */
UINT32 compute_crc32(const UINT8 *buf, UINTN len);

/**
 * Computes the CRC32 hash of a file on disk.
 *
 * @param root Root directory protocol.
 * @param path Path to the file.
 * @param out_crc Pointer to store the computed CRC32.
 * @return EFI_STATUS Status of the operation.
 */
EFI_STATUS compute_crc32_from_file(EFI_FILE_PROTOCOL *root, CHAR16 *path, UINT32 *out_crc);

#endif // CRC32_H
