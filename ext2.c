#include "ext2.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>

// EXT2 superblock structure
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
    uint32_t s_lastcheck;           // Time of last check
    uint32_t s_checkinterval;       // Maximal time between checks
    uint32_t s_creator_os;          // Creator OS
    uint32_t s_rev_level;           // Revision level
    uint16_t s_def_resuid;          // Default uid for reserved blocks
    uint16_t s_def_resgid;          // Default gid for reserved blocks
    uint32_t s_first_ino;           // First non-reserved inode
    uint16_t s_inode_size;          // Size of inode structure
    uint16_t s_block_group_nr;      // Block group number
    uint32_t s_feature_compat;      // Compatible feature set
    uint32_t s_feature_incompat;    // Incompatible feature set
    uint32_t s_feature_ro_compat;   // Read-only compatible feature set
    uint8_t s_uuid[16];             // 128-bit UUID
    char s_volume_name[16];         // Volume name
    char s_last_mounted[64];        // Directory where last mounted
    uint32_t s_algo_bitmap;         // For compression algorithms
    uint8_t s_prealloc_blocks;      // Number of blocks to preallocate
    uint8_t s_prealloc_dir_blocks;  // Number of blocks to preallocate for directories
    uint16_t s_padding1;            // Padding for alignment
    uint8_t s_journal_uuid[16];     // UUID of the journal
    uint32_t s_journal_inum;        // Inode number of the journal file
    uint32_t s_journal_dev;         // Device number of the journal file
    uint32_t s_last_orphan;         // Last orphan inode
    uint32_t s_hash_seed[4];        // Hash seed for directory indexing
    uint8_t s_def_hash_version;     // Default hash version
    uint8_t s_reserved[3];          // Reserved for future use
    uint32_t s_default_mount_opts;  // Default mount options
    uint32_t s_first_meta_bg;       // First metablock group
    uint32_t s_reserved2[190];      // Reserved for future use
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
    printf("------ Filesystem Information ------\n\n");
    printf("Filesystem: EXT2\n\n");
    printf("INODE INFO\n");
    printf("\t Size: %u\n", sb.s_inode_size);
    printf("\t Num Inodes: %u\n", sb.s_inodes_count);
    printf("\t First Inode: %u\n", sb.s_first_ino);
    printf("\t Inodes Group: %u\n", sb.s_inodes_per_group);
    printf("\t Free Inodes: %u\n\n", sb.s_free_inodes_count);

    printf("INFO BLOCK\n");
    printf("\t Block size: %u\n", 1024 << sb.s_log_block_size);
    printf("\t Reserved blocks: %u\n", sb.s_r_blocks_count);
    printf("\t Free blocks: %u\n", sb.s_free_blocks_count);
    printf("\t Total blocks: %u\n", sb.s_blocks_count);
    printf("\t First block: %u\n", sb.s_first_data_block);
    printf("\t Group blocks: %u\n", sb.s_blocks_per_group);
    printf("\t Group frags: %u\n\n", sb.s_frags_per_group);

    printf("INFO VOLUME\n");
    printf("\t Volume name: %.16s\n", sb.s_volume_name);
    // Convert UNIX timestamps to readable dates
    char last_check_time[64];
    char last_mount_time[64];
    char last_write_time[64];

    // Last checked
    if (sb.s_lastcheck) {
        time_t check_time = (time_t)sb.s_lastcheck;
        strftime(last_check_time, sizeof(last_check_time), 
                 "%a %b %d %H:%M:%S %Y", localtime(&check_time));
        printf("\t Last Checked: %s\n", last_check_time);
    } else {
        printf("\t Last Checked: Never\n");
    }
    
    // Last mounted
    if (sb.s_mtime) {
        time_t mount_time = (time_t)sb.s_mtime;
        strftime(last_mount_time, sizeof(last_mount_time), 
                 "%a %b %d %H:%M:%S %Y", localtime(&mount_time));
        printf("\t Last Mounted: %s\n", last_mount_time);
    } else {
        printf("\t Last Mounted: Never\n");
    }
    
    // Last written
    if (sb.s_wtime) {
        time_t write_time = (time_t)sb.s_wtime;
        strftime(last_write_time, sizeof(last_write_time), 
                 "%a %b %d %H:%M:%S %Y", localtime(&write_time));
        printf("\t Last Written: %s\n", last_write_time);
    } else {
        printf("\t Last Written: Never\n");
    }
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
