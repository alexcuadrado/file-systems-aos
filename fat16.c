#include "fat16.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

// FAT16 Boot Sector structure (simplified)
typedef struct
{
    uint8_t jmpBoot[3];  // Jump instruction to boot code
    char OEMName[8];     // OEM Name (padded with spaces)
    uint16_t bytsPerSec; // Bytes per sector
    uint8_t secPerClus;  // Sectors per cluster
    uint16_t rsvdSecCnt; // Reserved sectors count
    uint8_t numFATs;     // Number of FAT copies
    uint16_t rootEntCnt; // Root directory entries
    uint16_t totSec16;   // Total sectors (16-bit)
    uint8_t media;       // Media descriptor
    uint16_t FATSz16;    // Sectors per FAT (16-bit)
    uint16_t secPerTrk;  // Sectors per track
    uint16_t numHeads;   // Number of heads
    uint32_t hiddSec;    // Hidden sectors
    uint32_t totSec32;   // Total sectors (32-bit)
    uint8_t drvNum;      // Drive number
    uint8_t reserved;    // Reserved
    uint8_t bootSig;     // Extended boot signature
    uint32_t volID;      // Volume serial number
    char volLab[11];     // Volume label (padded with spaces)
    char filSysType[8];  // "FAT16   " (padded with spaces)
} __attribute__((packed)) fat16_boot_sector;

int is_fat16(const char *filesystem_path)
{
    FILE *fs_file = fopen(filesystem_path, "rb");
    if (!fs_file)
    {
        printf("Error: Unable to open filesystem at %s\n", filesystem_path);
        return 0;
    }

    fat16_boot_sector bs;

    // Read the boot sector
    size_t read_bytes = fread(&bs, sizeof(fat16_boot_sector), 1, fs_file);
    fclose(fs_file);

    if (read_bytes != 1)
    {
        return 0;
    }

    // Ensure this is a valid FAT filesystem first
    if (!((bs.jmpBoot[0] == 0xEB && bs.jmpBoot[2] == 0x90) || bs.jmpBoot[0] == 0xE9))
    {
        return 0;
    }

    uint32_t rootDirSectors = ((bs.rootEntCnt * 32) + (bs.bytsPerSec - 1)) / bs.bytsPerSec;

    uint16_t fatSize;
    if (bs.FATSz16 != 0)
    {
        fatSize = bs.FATSz16;
    }
    else
    {
        return 0; // FAT32 or other type, not FAT16
    }

    uint32_t totSec;
    if (bs.totSec16 != 0)
    {
        totSec = bs.totSec16;
    }
    else
    {
        totSec = bs.totSec32;
    }

    uint32_t dataSec = totSec - (bs.rsvdSecCnt + (bs.numFATs * fatSize) + rootDirSectors);

    uint32_t countOfClusters = dataSec / bs.secPerClus;

    // FAT type determination
    if (countOfClusters >= 4085 && countOfClusters < 65525)
    {
        return 1; // It's FAT16
    }

    return 0; // FAT12, FAT32 or other
}

void fat16_info(const char *filesystem_path)
{
    FILE *fs_file = fopen(filesystem_path, "rb");
    if (!fs_file)
    {
        printf("Error: Unable to open filesystem at %s\n", filesystem_path);
        return;
    }

    fat16_boot_sector bs;

    // Read the boot sector
    fread(&bs, sizeof(fat16_boot_sector), 1, fs_file);
    fclose(fs_file);

    // Display filesystem information
    printf("------ Filesystem Information ------\n\n");
    printf("Filesystem: %.8s\n\n", bs.filSysType);
    printf("System name: %.8s\n", bs.OEMName);
    printf("Sector size: %u\n", bs.bytsPerSec);
    printf("Sectors per cluster: %u\n", bs.secPerClus);
    printf("Reserved sectors: %u\n", bs.rsvdSecCnt);
    printf("# of FATs: %u\n", bs.numFATs);
    printf("Max root entries: %u\n", bs.rootEntCnt);
    printf("Sectors per FAT: %u\n", bs.FATSz16);
    printf("Label: %.11s\n", bs.volLab);
}

void fat16_tree(const char *filesystem_path)
{
    if (!is_fat16(filesystem_path))
    {
        printf("Error: %s is not a FAT16 filesystem\n", filesystem_path);
        return;
    }

    printf("FAT16 Directory Tree for '%s':\n", filesystem_path);
    printf("-------------------------------\n");
    printf("Directory tree functionality is a placeholder.\n");
    printf("This would require implementing FAT traversal and directory entry parsing.\n");
}

void fat16_cat(const char *filesystem_path, const char *file_path)
{
    if (!is_fat16(filesystem_path))
    {
        printf("Error: %s is not a FAT16 filesystem\n", filesystem_path);
        return;
    }

    printf("FAT16 File Contents of '%s' in '%s':\n", file_path, filesystem_path);
    printf("----------------------------------------------\n");
    printf("File reading functionality is a placeholder.\n");
    printf("This would require implementing FAT chain traversal and file data reading.\n");
}
