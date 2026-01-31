#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <efi.h>
#include <efilib.h>
#include "console.h"

/**
 * Copies a file from srcPath to dstPath within the given root directory
 *
 * @param root Root directory protocol
 * @param srcPath Source file path
 * @param dstPath Destination file path
 * @return EFI_STATUS Status of the operation
 */
EFI_STATUS copy_file(EFI_FILE_PROTOCOL *root, CHAR16 *srcPath, CHAR16 *dstPath);

/**
 * Renames a file from oldPath to newPath within the given root directory by copying and deleting
 *
 * @param root Root directory protocol
 * @param oldPath Current file path
 * @param newPath New file path
 * @return EFI_STATUS Status of the operation
 */
EFI_STATUS rename_file(EFI_FILE_PROTOCOL *root, CHAR16 *oldPath, CHAR16 *newPath);

#endif // FILESYSTEM_H
