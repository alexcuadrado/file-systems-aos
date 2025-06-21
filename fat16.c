#include "fat16.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>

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

// FAT16 Directory Entry structure
typedef struct {
    char name[8];         // Short name (8 chars, space padded)
    char ext[3];          // Extension (3 chars, space padded)
    uint8_t attr;         // File attributes
    uint8_t reserved;     // Reserved for Windows NT
    uint8_t createTimeMs; // Creation time (milliseconds)
    uint16_t createTime;  // Creation time
    uint16_t createDate;  // Creation date
    uint16_t accessDate;  // Last access date
    uint16_t highCluster; // High word of first cluster (FAT32 only, 0 for FAT16)
    uint16_t modTime;     // Last modification time
    uint16_t modDate;     // Last modification date
    uint16_t firstCluster; // First cluster of file/directory
    uint32_t fileSize;    // File size in bytes
} __attribute__((packed)) fat16_directory_entry;

// File attribute flags
#define ATTR_READ_ONLY 0x01
#define ATTR_HIDDEN    0x02
#define ATTR_SYSTEM    0x04
#define ATTR_VOLUME_ID 0x08
#define ATTR_DIRECTORY 0x10
#define ATTR_ARCHIVE   0x20
#define ATTR_LONG_NAME (ATTR_READ_ONLY | ATTR_HIDDEN | ATTR_SYSTEM | ATTR_VOLUME_ID)

// FAT16 end of chain marker
#define FAT16_END_OF_CHAIN 0xFFFF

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

// Function to read a cluster from the data area
static void read_cluster(FILE *fs_file, fat16_boot_sector *bs, uint16_t cluster, void *buffer)
{
    uint32_t rootDirSectors = ((bs->rootEntCnt * 32) + (bs->bytsPerSec - 1)) / bs->bytsPerSec;
    uint32_t firstDataSector = bs->rsvdSecCnt + (bs->numFATs * bs->FATSz16) + rootDirSectors;
    uint32_t firstSectorOfCluster = ((cluster - 2) * bs->secPerClus) + firstDataSector;
    
    // Seek to the beginning of the cluster
    fseek(fs_file, firstSectorOfCluster * bs->bytsPerSec, SEEK_SET);
    
    // Read the entire cluster
    fread(buffer, bs->bytsPerSec, bs->secPerClus, fs_file);
}

// Function to get the next cluster in the FAT chain
static uint16_t get_next_cluster(FILE *fs_file, fat16_boot_sector *bs, uint16_t current_cluster)
{
    // Calculate the offset of the FAT entry
    uint32_t fat_offset = current_cluster * 2; // Each FAT entry is 2 bytes
    uint32_t fat_sector = bs->rsvdSecCnt + (fat_offset / bs->bytsPerSec);
    uint32_t ent_offset = fat_offset % bs->bytsPerSec;
    
    // Seek to the right place in the FAT
    fseek(fs_file, fat_sector * bs->bytsPerSec + ent_offset, SEEK_SET);
    
    // Read the FAT entry
    uint16_t next_cluster;
    fread(&next_cluster, sizeof(uint16_t), 1, fs_file);
    
    return next_cluster;
}

// Displays a formatted filename (removes spaces and converts to lowercase)
static void display_filename(const char *name, const char *ext)
{
    char formatted_name[13]; // 8 (name) + 1 (dot) + 3 (extension) + 1 (null)
    int i, j = 0;
    
    // Copy the name (removing spaces) and convert to lowercase
    for (i = 0; i < 8 && name[i] != ' '; i++) {
        char c = name[i];
        // Convert to lowercase if it's an uppercase letter
        if (c >= 'A' && c <= 'Z') {
            c = c + 32; // Difference between uppercase and lowercase in ASCII
        }
        formatted_name[j++] = c;
    }
    
    // Add extension if present
    if (ext[0] != ' ') {
        formatted_name[j++] = '.';
        for (i = 0; i < 3 && ext[i] != ' '; i++) {
            char c = ext[i];
            // Convert to lowercase if it's an uppercase letter
            if (c >= 'A' && c <= 'Z') {
                c = c + 32; // Difference between uppercase and lowercase in ASCII
            }
            formatted_name[j++] = c;
        }
    }
      formatted_name[j] = '\0';
    
    // Mostrar nombre sin corchetes, independientemente de si es directorio o archivo
    printf("%s", formatted_name);
}

// Recursive function to display directory contents
static void display_directory(FILE *fs_file, fat16_boot_sector *bs, uint16_t dir_cluster, int level, int is_root)
{
    fat16_directory_entry *entries;
    uint32_t max_entries;
    uint32_t entry_idx = 0;
    
    if (is_root) {
        // Root directory is a special case as it has a fixed location
        uint32_t rootDirSectors = ((bs->rootEntCnt * 32) + (bs->bytsPerSec - 1)) / bs->bytsPerSec;
        uint32_t firstRootDirSector = bs->rsvdSecCnt + (bs->numFATs * bs->FATSz16);
        
        // Seek to the beginning of the root directory
        fseek(fs_file, firstRootDirSector * bs->bytsPerSec, SEEK_SET);
        
        // Allocate buffer for the entire root directory
        entries = (fat16_directory_entry *)malloc(rootDirSectors * bs->bytsPerSec);
        if (!entries) {
            printf("Error: Memory allocation failed\n");
            return;
        }
        
        // Read the entire root directory
        fread(entries, bs->bytsPerSec, rootDirSectors, fs_file);
        
        max_entries = bs->rootEntCnt;
    } else {
        // For subdirectories, we need to follow the FAT chain
        uint32_t cluster_size = bs->bytsPerSec * bs->secPerClus;
        uint16_t current_cluster = dir_cluster;
        uint32_t total_size = 0;
        
        // First pass: determine the total size needed
        while (current_cluster < 0xFFF8) {
            total_size += cluster_size;
            current_cluster = get_next_cluster(fs_file, bs, current_cluster);
        }
        
        // Allocate buffer for the entire directory
        entries = (fat16_directory_entry *)malloc(total_size);
        if (!entries) {
            printf("Error: Memory allocation failed\n");
            return;
        }
        
        // Second pass: read all clusters of the directory
        current_cluster = dir_cluster;
        uint32_t offset = 0;
        
        while (current_cluster < 0xFFF8) {
            read_cluster(fs_file, bs, current_cluster, (uint8_t *)entries + offset);
            offset += cluster_size;
            current_cluster = get_next_cluster(fs_file, bs, current_cluster);
        }
        
        max_entries = total_size / sizeof(fat16_directory_entry);
    }
      // First count the valid entries to determine which one is the last
    uint32_t valid_entries_count = 0;
    uint32_t scan_idx = entry_idx;
    
    // Count valid entries
    while (scan_idx < max_entries) {
        fat16_directory_entry *scan_entry = &entries[scan_idx++];
        
        // End of directory
        if (scan_entry->name[0] == 0) {
            break;
        }
        
        // Skip deleted entries, volume labels
        if ((uint8_t)scan_entry->name[0] == 0xE5 || scan_entry->attr == ATTR_VOLUME_ID) {
            continue;
        }
        
        // Skip long filename entries
        if ((scan_entry->attr & ATTR_LONG_NAME) == ATTR_LONG_NAME) {
            continue;
        }
        
        // Skip "." and ".." directories
        if (scan_entry->name[0] == '.' && (scan_entry->name[1] == ' ' || 
            (scan_entry->name[1] == '.' && scan_entry->name[2] == ' '))) {
            continue;
        }
        
        valid_entries_count++;
    }
    
    // Process each directory entry
    uint32_t current_valid_entry = 0;
    
    while (entry_idx < max_entries) {
        fat16_directory_entry *entry = &entries[entry_idx++];
        
        // Skip free entries and volume labels
        if (entry->name[0] == 0) {
            break; // End of directory
        }
        if ((uint8_t)entry->name[0] == 0xE5 || entry->attr == ATTR_VOLUME_ID) {
            continue;
        }
        
        // Skip long filename entries
        if ((entry->attr & ATTR_LONG_NAME) == ATTR_LONG_NAME) {
            continue;
        }
        
        // Skip "." and ".." directories as they create cycles
        if (entry->name[0] == '.' && (entry->name[1] == ' ' || 
            (entry->name[1] == '.' && entry->name[2] == ' '))) {
            continue;
        }
        
        current_valid_entry++;
        int is_last_entry = (current_valid_entry == valid_entries_count);
        
        // Indent based on level
        for (int i = 0; i < level; i++) {
            printf("  ");
        }
        
        // Display the entry name
        if (level > 0) {
            // Use └── for the last entry, ├── for others
            if (is_last_entry) {
                printf("└── ");
            } else {
                printf("├── ");
            }
        }
        
        display_filename(entry->name, entry->ext);
        printf("\n");
        
        // If it's a directory, recurse
        if (entry->attr & ATTR_DIRECTORY) {
            display_directory(fs_file, bs, entry->firstCluster, level + 1, 0);
        }
    }
    
    free(entries);
}

void fat16_tree(const char *filesystem_path)
{
    if (!is_fat16(filesystem_path))
    {
        printf("Error: %s is not a FAT16 filesystem\n", filesystem_path);
        return;
    }

    FILE *fs_file = fopen(filesystem_path, "rb");
    if (!fs_file)
    {
        printf("Error: Unable to open filesystem at %s\n", filesystem_path);
        return;
    }

    fat16_boot_sector bs;
    
    // Read the boot sector
    fread(&bs, sizeof(fat16_boot_sector), 1, fs_file);
    
    printf("FAT16 Directory Tree for '%s':\n", filesystem_path);
    printf("-------------------------------\n");
    
    // Starting from the root directory
    display_directory(fs_file, &bs, 0, 0, 1);
    
    fclose(fs_file);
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
