#!/usr/bin/env python
"""Build the XSPI sNOR boot images for the STM32N657 NUCLEO board.

Usage:
  (Obsolète : le Makefile génère désormais l'en-tête du FSBL avec
  STM32_SigningTool_CLI ; la sous-commande `header` ci-dessous n'est plus
  utilisée et son en-tête maison n'a jamais démarré sur la carte.)
  python tools/mk_nor_image.py header <fsbl.bin> <fsbl.elf> <fsbl_nor.bin>
      fsbl_nor.bin = 512-byte image header (UM3234 Table 32) + fsbl payload,
      payload padded to a 32-byte boundary with 0xFF.
      The header entry point (offset 0x70) is the Reset_Handler symbol of
      fsbl.elf (thumb bit set): the BootROM jumps directly to that address
      (UM3234 5.1). fsbl.ld pins Reset_Handler right after the vector table
      so the address is deterministic; the value is always read from the
      ELF, never hardcoded.

  python tools/mk_nor_image.py assemble <fsbl_nor.bin> <app.bin> <nor_image.bin>
      nor_image.bin = fsbl_nor.bin @ 0x0
                     + [u32 LE app_size][app.bin] @ 0x100000
      The file is truncated right after the app section: the NPU weights at
      0x380000 are programmed separately and must not be erased/overwritten.

NOR layout (64 MB sNOR on XSPIM_P2):
  0x000000    FSBL image
  0x00100000  application section
  0x00380000  NPU weights (NOT included in any image built here)

Note: header offset 0x64 (image checksum) is written 0 - the algorithm is not
documented and the board is CLOSED-UNLOCKED, so the BootROM continues the boot
when the secure-boot check fails (UM3234).
"""

import argparse
import struct
import sys

HEADER_SIZE    = 0x200       # base image header block (512 B)
LOAD_ADDR      = 0x34108000  # payload load address (download buffer)
BUFFER_END     = 0x34180000  # end of the secure download buffer
APP_OFF        = 0x100000    # application section offset in the NOR
WEIGHTS_OFF    = 0x380000    # NPU weights region (kept intact)
MAGIC          = 0x324D5453  # 'S','T','M',0x32 (little-endian)


def elf_entry_point(elf_path):
    """Return the Reset_Handler address (thumb bit set) of a 32-bit LE ELF."""
    with open(elf_path, 'rb') as f:
        e = f.read()
    if e[:4] != b'\x7fELF' or e[4] != 1 or e[5] != 1:
        sys.exit('error: %s is not a 32-bit little-endian ELF' % elf_path)
    (e_shoff, _e_flags, _e_ehsize, _e_phentsize, _e_phnum,
     e_shentsize, e_shnum) = struct.unpack_from('<IIHHHHH', e, 32)
    shdrs = [struct.unpack_from('<10I', e, e_shoff + i * e_shentsize)
             for i in range(e_shnum)]
    for shdr in shdrs:
        (sh_name, sh_type, sh_flags, sh_addr, sh_off, sh_size,
         sh_link, sh_info, sh_addralign, sh_entsize) = shdr
        if sh_type != 2:                          # SHT_SYMTAB
            continue
        (strtab_off,) = struct.unpack_from('<I', e,
                                           e_shoff + sh_link * e_shentsize + 16)
        for j in range(sh_size // sh_entsize):
            (st_name, st_value, st_size, st_info, st_other, st_shndx,
             st_pad) = struct.unpack_from('<IIIBBBH', e, sh_off + j * sh_entsize)
            name = e[strtab_off + st_name:e.index(b'\x00', strtab_off + st_name)]
            if name == b'Reset_Handler':
                if not (LOAD_ADDR <= st_value < BUFFER_END):
                    sys.exit('error: Reset_Handler @ 0x%08x outside the download '
                             'buffer 0x%08x..0x%08x'
                             % (st_value, LOAD_ADDR, BUFFER_END))
                return st_value | 1               # thumb bit
    sys.exit('error: Reset_Handler symbol not found in %s' % elf_path)


def build_header(payload_len, entry_addr):
    """Return the 512-byte base image header for a payload of payload_len bytes."""
    h = bytearray(HEADER_SIZE)
    struct.pack_into('<I', h, 0x00, MAGIC)        # magic 'STM\x32'
    # 0x04 image signature (768 bits): 0 -> unsigned image
    # 0x64 image checksum: 0 (dev cycle, see module docstring)
    struct.pack_into('<I', h, 0x68, 0x00020300)   # header version (v2.3)
    struct.pack_into('<I', h, 0x6C, payload_len)  # image length
    struct.pack_into('<I', h, 0x70, entry_addr)   # image entry point
    # 0x74 reserved1: 0
    struct.pack_into('<I', h, 0x78, LOAD_ADDR)    # load address
    # 0x7C reserved2: 0
    # 0x80 version (anti-rollback): 0
    # 0x84 extension flags: 0 (no extension headers)
    # 0x88 post header length: 0
    # 0x90 binary type: 0 (dev mode)
    # 0x94 PAD: 0
    # 0x98 nonsecure payload length: 0
    # 0x9C nonsecure payload hash: 0
    return bytes(h)


def cmd_header(args):
    entry = elf_entry_point(args.fsbl_elf)
    with open(args.fsbl_bin, 'rb') as f:
        payload = f.read()
    if not payload:
        sys.exit('error: empty FSBL binary')
    payload += b'\xff' * ((-len(payload)) % 32)   # 32-byte aligned payload
    img = build_header(len(payload), entry) + payload
    with open(args.out, 'wb') as f:
        f.write(img)
    print('%s: header %x B + payload %x B (32 B aligned) = %x B @ NOR 0x0, '
          'entry 0x%08x' % (args.out, HEADER_SIZE, len(payload), len(img), entry))


def cmd_assemble(args):
    with open(args.fsbl_nor, 'rb') as f:
        fsbl = f.read()
    with open(args.app_bin, 'rb') as f:
        app = f.read()
    if len(app) >= WEIGHTS_OFF:
        sys.exit('error: app.bin too large - would collide with the weights '
                 'region @ 0x%x' % WEIGHTS_OFF)
    end = APP_OFF + 4 + len(app)
    size = max(len(fsbl), end)
    img = bytearray(size)
    img[0:len(fsbl)] = fsbl
    struct.pack_into('<I', img, APP_OFF, len(app))
    img[APP_OFF + 4:end] = app
    with open(args.out, 'wb') as f:
        f.write(img)
    print('%s: %x B | fsbl %x B @ 0x0, app %x B @ 0x%x '
          '(weights @ 0x%x not included)' % (args.out, size, len(fsbl),
                                             len(app), APP_OFF, WEIGHTS_OFF))


def main():
    p = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest='cmd', required=True)
    ph = sub.add_parser('header', help='build the FSBL image (header + payload)')
    ph.add_argument('fsbl_bin')
    ph.add_argument('fsbl_elf')
    ph.add_argument('out')
    pa = sub.add_parser('assemble', help='assemble the full NOR image')
    pa.add_argument('fsbl_nor')
    pa.add_argument('app_bin')
    pa.add_argument('out')
    args = p.parse_args()
    if args.cmd == 'header':
        cmd_header(args)
    else:
        cmd_assemble(args)


if __name__ == '__main__':
    main()
