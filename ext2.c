#include "ext2.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

// EXT2 superblock structure (simplified)
typedef struct {
    uint32_t s_inodes_count;        // Inodes count
    uint32_t s_blocks_count;        // Blocks count
    uint32_t s_r_blocks_count;      // Reserved blocks count
    uint32_t s_free_blocks_count;   // Free blocks count
    uint32_t s_free_inodes_count;   // Free inodes count
    uint32_t s_first_data_block;    // First data block
    uint32_t s_log_block_size;      // Block size
    uint32_t s_log_frag_size;       // Fragment size
    uint32_t s_blocks_per_group;    // Blocks per group
    uint32_t s_frags_per_group;     // Fragments per group
    uint32_t s_inodes_per_group;    // Inodes per group
    uint32_t s_mtime;               // Mount time
    uint32_t s_wtime;               // Write time
    uint16_t s_mnt_count;           // Mount count
    uint16_t s_max_mnt_count;       // Maximal mount count
    uint16_t s_magic;               // Magic signature
    uint16_t s_state;               // File system state
    uint16_t s_errors;              // Behaviour when detecting errors
    uint16_t s_minor_rev_level;     // Minor revision level
} ext2_super_block;

// Magic number for EXT2 filesystem
#define EXT2_SUPER_MAGIC 0xEF53

// Offset of superblock in EXT2 filesystem
#define EXT2_SUPERBLOCK_OFFSET 1024

int is_ext2(const char *filesystem_path) {
    FILE *fs_file = fopen(filesystem_path, "rb");
    if (!fs_file) {
        printf("Error: Unable to open filesystem at %s\n", filesystem_path);
        return 0;
    }

    ext2_super_block sb;
    
    // Seek to the superblock position
    fseek(fs_file, EXT2_SUPERBLOCK_OFFSET, SEEK_SET);
    
    // Read the superblock
    size_t read_bytes = fread(&sb, sizeof(ext2_super_block), 1, fs_file);
    fclose(fs_file);

    if (read_bytes != 1) {
        return 0;
    }
    
    // Check if the magic number matches EXT2
    return sb.s_magic == EXT2_SUPER_MAGIC;
}

void ext2_info(const char *filesystem_path) {
    FILE *fs_file = fopen(filesystem_path, "rb");
    if (!fs_file) {
        printf("Error: Unable to open filesystem at %s\n", filesystem_path);
        return;
    }

    ext2_super_block sb;
    
    // Seek to the superblock position
    fseek(fs_file, EXT2_SUPERBLOCK_OFFSET, SEEK_SET);
    
    // Read the superblock
    fread(&sb, sizeof(ext2_super_block), 1, fs_file);
    fclose(fs_file);

    // Display filesystem information
    printf("EXT2 Filesystem Information for '%s':\n", filesystem_path);
    printf("----------------------------------------\n");
    printf("Inodes count: %u\n", sb.s_inodes_count);
    printf("Blocks count: %u\n", sb.s_blocks_count);
    printf("Reserved blocks count: %u\n", sb.s_r_blocks_count);
    printf("Free blocks count: %u\n", sb.s_free_blocks_count);
    printf("Free inodes count: %u\n", sb.s_free_inodes_count);
    printf("Block size: %u bytes\n", 1024 << sb.s_log_block_size);
    printf("Magic signature: 0x%04X\n", sb.s_magic);
}

void ext2_tree(const char *filesystem_path) {
    if (!is_ext2(filesystem_path)) {
        printf("Error: %s is not an EXT2 filesystem\n", filesystem_path);
        return;
    }

    printf("EXT2 Directory Tree for '%s':\n", filesystem_path);
    printf("-------------------------------\n");
    printf("Directory tree functionality is a placeholder.\n");
    printf("This would require implementing inode and directory entry parsing.\n");
}

void ext2_cat(const char *filesystem_path, const char *file_path) {
    if (!is_ext2(filesystem_path)) {
        printf("Error: %s is not an EXT2 filesystem\n", filesystem_path);
        return;
    }

    printf("EXT2 File Contents of '%s' in '%s':\n", file_path, filesystem_path);
    printf("----------------------------------------------\n");
    printf("File reading functionality is a placeholder.\n");
    printf("This would require implementing inode and file data block parsing.\n");
}
