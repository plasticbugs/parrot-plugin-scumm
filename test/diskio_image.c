// diskio_image.c -- FatFs's disk on the Mac: a disk image file
// (SCUMM_FATFS=image), so the host runs the cart's file layer
// (frank_quest_fs.c, backends/fs/rp2350) as plugin/diskio.c does on the card.
#include <stdio.h>
#include <stdlib.h>

#include "fatfs/ff.h"
#include "fatfs/diskio.h"

static FILE *img;
// for tests: sectors read, and of those the FAT's (before the first cluster)
unsigned long diskio_image_sectors, diskio_image_fat_sectors;
static unsigned long data_start;

DSTATUS disk_initialize(BYTE pdrv) {
    const char *p = getenv("SCUMM_FATFS");
    if (pdrv || !p) return STA_NOINIT;
    if (!img) {
        img = fopen(p, "r+b");
        unsigned char bpb[512];
        if (img && fread(bpb, 1, 512, img) == 512) {   // (FAT32's BPB: reserved, FATs, a FAT's sectors)
            unsigned res = bpb[14] | bpb[15] << 8, nf = bpb[16];
            unsigned long fsz = bpb[36] | bpb[37] << 8 | (unsigned long)bpb[38] << 16 | (unsigned long)bpb[39] << 24;
            data_start = res + nf * fsz;
        }
    }
    return img ? 0 : STA_NOINIT;
}

DSTATUS disk_status(BYTE pdrv) { return pdrv || !img ? STA_NOINIT : 0; }

DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count) {
    if (pdrv || !img) return RES_NOTRDY;
    diskio_image_sectors += count;
    if (sector < data_start) diskio_image_fat_sectors += count;
    if (fseeko(img, (off_t)sector * 512, SEEK_SET)) return RES_ERROR;
    return fread(buff, 512, count, img) == count ? RES_OK : RES_ERROR;
}

DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count) {
    if (pdrv || !img) return RES_NOTRDY;
    if (fseeko(img, (off_t)sector * 512, SEEK_SET)) return RES_ERROR;
    return fwrite(buff, 512, count, img) == count ? RES_OK : RES_ERROR;
}

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff) {
    if (pdrv || !img) return RES_NOTRDY;
    switch (cmd) {
    case CTRL_SYNC:        fflush(img); return RES_OK;
    case GET_SECTOR_SIZE:  *(WORD *)buff = 512; return RES_OK;
    case GET_BLOCK_SIZE:   *(DWORD *)buff = 1; return RES_OK;
    default:               return RES_PARERR;
    }
}

DWORD get_fattime(void) { return (DWORD)(2026 - 1980) << 25 | 1u << 21 | 1u << 16; }

// the cart's heap.c: whole-file reads, and FatFs's LFN buffers
void *psram_malloc(size_t n) { return malloc(n); }
void psram_free(void *p) { free(p); }
