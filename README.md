# rEFInd Bootloader Repair Tool

Dual-booting Linux and Windows using the [rEFInd bootloader](https://www.rodsbooks.com/refind/) produces some problems
on certain UEFI systems. One possible solution is to use the original Windows Boot EFI entry but replace the Windows
bootloader with the rEFInd binary. This approach is documented here: <https://rodsbooks.com/refind/installing.html#manual_renaming>.

The drawback of this approach is that Windows updates might overwrite the `bootmgfw.efi` file again, resulting in
rEFInd not being executed on system start and requiring manual fixing.

This UEFI application repairs the rEFInd bootloader by backing up the Windows bootloader as `bootmgfw-win.efi` and replacing the
original with the rEFInd bootloader.

The tool will:

1. Check if a repair is needed by comparing the hashes of `bootmgfw.efi` and the rEFInd EFI file
2. Rename the current Windows bootloader to `bootmgfw-win.efi`
3. Restore rEFInd from `/EFI/backup/refind_x64.efi` as `/EFI/Microsoft/Boot/bootmgfw.efi`
4. Reboot the system

The repair tool can be added to the UEFI list of available boot options and can be manually invoked when the
rEFInd bootloader was overwritten.

Note:

- This approach does not work with Secure Boot due to neither this tool nor the overwritten Windows bootloader being signed.
- You need to install rEFInd properly once before, including storing the `refind.conf` and other required files in the right place.
- You need to create a backup of the rEFInd binary (and optionally also the related config files and directories) in `/EFI/backup/`.
- Manual configuration for chainloading Windows needs to be adapted to use the `bootmgfw-win.efi` file.

## Building

Ensure you have these libraries and tools installed for building the EFI binary:

- `gcc`
- `gnu-efi`
- `make`
- `binutils`

To build the tool run:

```sh
make
```

This will produce `repair-refind.efi` in the project directory.

## Installation

You can install the EFI binary to your ESP using:

```sh
sudo make install
```

This will copy `repair-refind.efi` to `/boot/efi/EFI/repair/repair-refind.efi`.
Ensure the backup rEFInd binary is present at `/EFI/backup/refind_x64.efi` on the ESP before starting the tool.

After installation you need to add the EFI file to your UEFI NVRAM's list of boot options.
This can be done using the `efibootmgr` util.

```sh
sudo efibootmgr -c -d /dev/sdX -p Y -L "rEFInd Repair" -l '\EFI\repair\repair-refind.efi'
```

Replace `/dev/sdX` with the disk of your ESP (e.g., `/dev/sda`), and `Y` with your ESP partition number (e.g., `1`)

## License

This project is licensed under GPL-3.0.  
Copyright 2026 Erik Michelson
