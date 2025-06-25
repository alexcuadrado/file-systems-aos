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

// Parse a path string into its component parts
static void parse_path(const char *path, char **parts, int *num_parts)
{
    char *path_copy = strdup(path);
    if (!path_copy) {
        printf("Error: Memory allocation failed\n");
        *num_parts = 0;
        return;
    }
    
    *num_parts = 0;
    char *token = strtok(path_copy, "/\\");
    
    while (token != NULL && *num_parts < 256) { // Limitar a 256 componentes
        parts[(*num_parts)++] = strdup(token);
        token = strtok(NULL, "/\\");
    }
    
    free(path_copy);
}

// Free memory allocated by parse_path
static void free_path_parts(char **parts, int num_parts)
{
    for (int i = 0; i < num_parts; i++) {
        free(parts[i]);
    }
}

// Convert filename string to FAT16 8.3 format (uppercase, space padded)
static void filename_to_83(const char *filename, char *name, char *ext)
{
    // Initialize with spaces
    memset(name, ' ', 8);
    memset(ext, ' ', 3);
    
    const char *dot = strrchr(filename, '.');
    size_t name_len;
    
    if (dot) {
        // We have an extension
        name_len = dot - filename;
        if (name_len > 8) name_len = 8; // Truncate to 8 chars
        
        // Copy name part (without extension)
        for (size_t i = 0; i < name_len; i++) {
            char c = filename[i];
            if (c >= 'a' && c <= 'z') {
                c = c - 32; // Convert to uppercase
            }
            name[i] = c;
        }
        
        // Copy extension (without the dot)
        dot++;
        for (size_t i = 0; i < 3 && dot[i]; i++) {
            char c = dot[i];
            if (c >= 'a' && c <= 'z') {
                c = c - 32; // Convert to uppercase
            }
            ext[i] = c;
        }
    } else {
        // No extension
        name_len = strlen(filename);
        if (name_len > 8) name_len = 8; // Truncate to 8 chars
        
        // Copy name part
        for (size_t i = 0; i < name_len; i++) {
            char c = filename[i];
            if (c >= 'a' && c <= 'z') {
                c = c - 32; // Convert to uppercase
            }
            name[i] = c;
        }
    }
}

// Find a directory entry by name in the specified directory
static int find_entry(FILE *fs_file, fat16_boot_sector *bs, uint16_t dir_cluster, 
                     int is_root, const char *search_name, fat16_directory_entry *result)
{
    fat16_directory_entry *entries;
    uint32_t max_entries;
    uint32_t entry_idx = 0;
    
    char search_name_83[8];
    char search_ext_83[3];
    filename_to_83(search_name, search_name_83, search_ext_83);
    
    if (is_root) {
        // Root directory handling
        uint32_t rootDirSectors = ((bs->rootEntCnt * 32) + (bs->bytsPerSec - 1)) / bs->bytsPerSec;
        uint32_t firstRootDirSector = bs->rsvdSecCnt + (bs->numFATs * bs->FATSz16);
        
        fseek(fs_file, firstRootDirSector * bs->bytsPerSec, SEEK_SET);
        
        entries = (fat16_directory_entry *)malloc(rootDirSectors * bs->bytsPerSec);
        if (!entries) {
            printf("Error: Memory allocation failed\n");
            return 0;
        }
        
        fread(entries, bs->bytsPerSec, rootDirSectors, fs_file);
        max_entries = bs->rootEntCnt;
    } else {
        // Subdirectory handling
        uint32_t cluster_size = bs->bytsPerSec * bs->secPerClus;
        uint16_t current_cluster = dir_cluster;
        uint32_t total_size = 0;
        
        // Calculate total size needed
        while (current_cluster < 0xFFF8) {
            total_size += cluster_size;
            current_cluster = get_next_cluster(fs_file, bs, current_cluster);
        }
        
        entries = (fat16_directory_entry *)malloc(total_size);
        if (!entries) {
            printf("Error: Memory allocation failed\n");
            return 0;
        }
        
        current_cluster = dir_cluster;
        uint32_t offset = 0;
        
        // Read all clusters of the directory
        while (current_cluster < 0xFFF8) {
            read_cluster(fs_file, bs, current_cluster, (uint8_t *)entries + offset);
            offset += cluster_size;
            current_cluster = get_next_cluster(fs_file, bs, current_cluster);
        }
        
        max_entries = total_size / sizeof(fat16_directory_entry);
    }
    
    int found = 0;
    
    // Search through all entries
    while (entry_idx < max_entries) {
        fat16_directory_entry *entry = &entries[entry_idx++];
        
        if (entry->name[0] == 0) {
            break; // End of directory
        }
        
        if ((uint8_t)entry->name[0] == 0xE5 || entry->attr == ATTR_VOLUME_ID) {
            continue; // Skip deleted entries and volume labels
        }
        
        if ((entry->attr & ATTR_LONG_NAME) == ATTR_LONG_NAME) {
            continue; // Skip long name entries
        }
        
        // Check if this entry matches our search
        if (memcmp(entry->name, search_name_83, 8) == 0 && 
            memcmp(entry->ext, search_ext_83, 3) == 0) {
            memcpy(result, entry, sizeof(fat16_directory_entry));
            found = 1;
            break;
        }
    }
    
    free(entries);
    return found;
}

// Read a file content following the FAT chain
static void read_file_content(FILE *fs_file, fat16_boot_sector *bs, uint16_t start_cluster, uint32_t file_size)
{
    uint32_t cluster_size = bs->bytsPerSec * bs->secPerClus;
    uint16_t current_cluster = start_cluster;
    uint32_t bytes_read = 0;
    uint8_t *cluster_buffer = (uint8_t *)malloc(cluster_size);
    
    if (!cluster_buffer) {
        printf("Error: Memory allocation failed\n");
        return;
    }
    
    while (current_cluster < 0xFFF8 && bytes_read < file_size) {
        // Read this cluster
        read_cluster(fs_file, bs, current_cluster, cluster_buffer);
        
        // Output the data from this cluster
        uint32_t bytes_to_output = cluster_size;
        if (bytes_read + bytes_to_output > file_size) {
            bytes_to_output = file_size - bytes_read;
        }
        
        // Write to stdout, handling text data appropriately
        for (uint32_t i = 0; i < bytes_to_output; i++) {
            putchar(cluster_buffer[i]);
        }
        
        bytes_read += bytes_to_output;
        
        // Get next cluster
        current_cluster = get_next_cluster(fs_file, bs, current_cluster);
    }
    
    free(cluster_buffer);
}

void fat16_cat(const char *filesystem_path, const char *file_path)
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
    
    // Parse the file path
    char *path_parts[256]; // Maximum path components
    int num_parts = 0;
    parse_path(file_path, path_parts, &num_parts);
    
    if (num_parts == 0) {
        printf("Error: Invalid file path\n");
        fclose(fs_file);
        return;
    }
    
    // Start from the root directory
    uint16_t current_dir_cluster = 0;
    int is_root = 1;
    fat16_directory_entry entry;
    int found = 0;
    
    // Navigate through the directory structure
    for (int i = 0; i < num_parts; i++) {
        found = find_entry(fs_file, &bs, current_dir_cluster, is_root, path_parts[i], &entry);
        
        if (!found) {
            printf("Error: Path component '%s' not found\n", path_parts[i]);
            free_path_parts(path_parts, num_parts);
            fclose(fs_file);
            return;
        }
        
        // If this is the last component, it should be a file
        if (i == num_parts - 1) {
            if (entry.attr & ATTR_DIRECTORY) {
                printf("Error: '%s' is a directory, not a file\n", path_parts[i]);
                free_path_parts(path_parts, num_parts);
                fclose(fs_file);
                return;
            }
            
            // We found the file!
            break;
        } else {
            // This should be a directory for navigation
            if (!(entry.attr & ATTR_DIRECTORY)) {
                printf("Error: '%s' is a file, not a directory\n", path_parts[i]);
                free_path_parts(path_parts, num_parts);
                fclose(fs_file);
                return;
            }
            
            // Move to this directory
            current_dir_cluster = entry.firstCluster;
            is_root = 0;
        }
    }
    
    if (found) {        
        // Read and output the file content
        read_file_content(fs_file, &bs, entry.firstCluster, entry.fileSize);
        printf("\n"); // Add a newline at the end
    }
    
    free_path_parts(path_parts, num_parts);
    fclose(fs_file);
}
