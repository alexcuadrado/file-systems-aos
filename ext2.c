#include "ext2.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>  // Needed for malloc() and free()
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
} __attribute__((packed)) ext2_super_block;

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

#define EXT2_S_IFDIR 0x4000  // Directory
#define EXT2_S_IFREG 0x8000  // Regular file

// EXT2 Directory Entry structure
typedef struct {
    uint32_t inode;         // Inode number
    uint16_t rec_len;       // Directory entry length
    uint8_t  name_len;      // Name length
    uint8_t  file_type;     // File type
    char     name[256];     // File name
} __attribute__((packed)) ext2_dir_entry;

// EXT2 Inode structure
typedef struct {
    uint16_t i_mode;        // File type and permissions
    uint16_t i_uid;         // Lower 16-bits of owner UID
    uint32_t i_size;        // Size in bytes
    uint32_t i_atime;       // Last access time
    uint32_t i_ctime;       // Creation time
    uint32_t i_mtime;       // Last modification time
    uint32_t i_dtime;       // Deletion time
    uint16_t i_gid;         // Lower 16-bits of group ID
    uint16_t i_links_count; // Hard links count
    uint32_t i_blocks;      // Blocks count (512-byte blocks)
    uint32_t i_flags;       // File flags
    uint32_t i_osd1;        // OS-dependent value
    uint32_t i_block[15];   // Pointers to blocks
    uint32_t i_generation;  // File version (for NFS)
    uint32_t i_file_acl;    // File ACL
    uint32_t i_dir_acl;     // Directory ACL
    uint32_t i_faddr;       // Fragment address
    uint32_t i_osd2[3];     // OS-dependent values
} __attribute__((packed)) ext2_inode;

// EXT2 Group Descriptor
typedef struct {
    uint32_t bg_block_bitmap;      // Block bitmap block
    uint32_t bg_inode_bitmap;      // Inode bitmap block
    uint32_t bg_inode_table;       // Inode table block
    uint16_t bg_free_blocks_count; // Free blocks count
    uint16_t bg_free_inodes_count; // Free inodes count
    uint16_t bg_used_dirs_count;   // Used directories count
    uint16_t bg_pad;               // Padding
    uint32_t bg_reserved[3];       // Reserved
} __attribute__((packed)) ext2_group_desc;



// PASOS: 
// 1. MIRAR EN QUE BLOQUE ESTA EL INODO
// 2. MIRAR LA BLOCK GROUP DESC TABLE PARA LOCALIZAR LA TABLA DE INODOS
// 3. BUSCAR EN LA TABLA EL INDICE DEL INODO QUE QUEREMOS
// 4. LEER ESE INODO

// Read an inode from the filesystem
ext2_inode *read_inode(FILE *fs_file, ext2_super_block *sb, uint32_t inode_no) {
    // Inode numbers start at 1, but array indices start at 0
    inode_no--;
    
    // Calculate block group
    uint32_t block_group = inode_no / sb->s_inodes_per_group;
    
    // Calculate local inode index within the group
    uint32_t local_inode = inode_no % sb->s_inodes_per_group;
    
    // Read group descriptor
    ext2_group_desc group_desc;
    uint32_t group_desc_offset = (sb->s_first_data_block + 1) * (1024 << sb->s_log_block_size);
    fseek(fs_file, group_desc_offset + (block_group * sizeof(ext2_group_desc)), SEEK_SET);
    fread(&group_desc, sizeof(ext2_group_desc), 1, fs_file);
    
    // Calculate inode table offset and read inode
    uint32_t block_size = 1024 << sb->s_log_block_size;
    uint32_t inode_offset = (group_desc.bg_inode_table * block_size) + (local_inode * sb->s_inode_size);
    
    ext2_inode *inode = (ext2_inode *)malloc(sizeof(ext2_inode));
    if (!inode) {
        printf("Error: Memory allocation failed\n");
        return NULL;
    }
    
    fseek(fs_file, inode_offset, SEEK_SET);
    fread(inode, sizeof(ext2_inode), 1, fs_file);
    
    return inode;
}


// PASOS:
// 1. CALCULAR EL TAMAÑO DE BLOQUE (MIRANDO EN SUPERBLOQUE)
// 2. CALCULAR EL OFFSET, HASTA EL BLOQUE QUE SE QUIERE LEER 
// SI QUIERO BLOQUE 2, ME MOVERE 2 * BLOCKSIZE

// Read block content
void *read_block(FILE *fs_file, ext2_super_block *sb, uint32_t block_no) {
    uint32_t block_size = 1024 << sb->s_log_block_size;
    uint32_t offset = block_no * block_size;
    
    void *block = malloc(block_size);
    if (!block) {
        printf("Error: Memory allocation failed\n");
        return NULL;
    }
    
    fseek(fs_file, offset, SEEK_SET);
    fread(block, block_size, 1, fs_file);
    
    return block;
}


// MIRAMOS EN EL CAMPO i_mode DEL INODO PARA VER QUE TIPO DE ARHIVO ES
// Print file type
void print_file_type(uint16_t mode) {
    if (mode & EXT2_S_IFDIR)
        printf("d");
    else if (mode & EXT2_S_IFREG) // archivo normal
        printf("-");
    else
        printf("?");
}

// -------------------------------------------------------------------------------
// PASOS:
// 1. LEER INODO, EMPEZANDO POR INODO 2 QUE ES LA RAIZ (1 LLAMADA) 
// 2. COMPRUEBA SI ES UN DIRECTORIO, SI LO ES TERMINA 
// 3. CALCULAR TAMAÑO DE BLOQUE PARA SABER CUANDO SE ACABA DE LEER UN BLOQUE Y PASAR AL SIGUIENTE 
// 4. LEER BLOQUE
// 5. PARA CADA BLOQUE:
//        Leer todas las ext2_dir_entry (los directorios)
//        LEER EL INODO DEL DIRECTORIO (si no tiene o no tiene records lo salta)
//        MIRAR NOMBRE DEL ARCHIVO
//        SI SON ARHVIOS OCULTOS (".","..") IGNORAMOS
//        IMPRIMIR TIPO DE ARCHIVO (normal o dir) 
//        SI ES ARCHIVO NORMAL IMPRIME TAMAÑO, SINO NUEVA LLAMADA RECURSIVA AUMENTANDO EL NIVEL,PASANDOLE EL INODO DE ESE DIR ENTRY
// UNA VEZ YA HEMOS ACABADO LIBERAMOS LA MEM UTILIZADA

// Print directory tree recursively
void print_directory(FILE *fs_file, ext2_super_block *sb, uint32_t inode_no, int level) {
    ext2_inode *inode = read_inode(fs_file, sb, inode_no);
    if (!inode) return;
    
    // Check if inode is a directory
    if (!(inode->i_mode & EXT2_S_IFDIR)) {
        free(inode);
        return;
    }
    
    uint32_t block_size = 1024 << sb->s_log_block_size;
    
    // Process direct blocks only (for simplicity)
    for (int i = 0; i < 12 && inode->i_block[i]; i++) {
        char *block_data = (char *)read_block(fs_file, sb, inode->i_block[i]);
        if (!block_data) {
            free(inode);
            return;
        }
        
        uint32_t offset = 0;
        while (offset < block_size) {
            ext2_dir_entry *dir_entry = (ext2_dir_entry *)(block_data + offset);
            
            // Skip null entries
            if (dir_entry->inode == 0 || dir_entry->rec_len == 0) {
                offset += dir_entry->rec_len;
                continue;
            }
            
            // Extract filename
            char filename[256];
            memcpy(filename, dir_entry->name, dir_entry->name_len);
            filename[dir_entry->name_len] = '\0';
            
            // Skip "." and ".." entries for cleaner output
            if (strcmp(filename, ".") != 0 && strcmp(filename, "..") != 0) {
                // Print indentation based on level
                for (int j = 0; j < level; j++) printf("  ");
                
                // Read the target inode to determine its type
                ext2_inode *entry_inode = read_inode(fs_file, sb, dir_entry->inode);
                if (entry_inode) {
                    print_file_type(entry_inode->i_mode);
                    printf(" %s", filename);
                    
                    // Show size for regular files
                    if (entry_inode->i_mode & EXT2_S_IFREG) {
                        printf(" (%u bytes)", entry_inode->i_size);
                    }
                    printf("\n");
                    
                    // Recursively process directories
                    if (entry_inode->i_mode & EXT2_S_IFDIR) {
                        print_directory(fs_file, sb, dir_entry->inode, level + 1);
                    }
                    
                    free(entry_inode);
                }
            }
            
            offset += dir_entry->rec_len;
        }
        
        free(block_data);
    }
    
    free(inode);
}

void ext2_tree(const char *filesystem_path) {
    if (!is_ext2(filesystem_path)) {
        printf("Error: %s is not an EXT2 filesystem\n", filesystem_path);
        return;
    }
    
    FILE *fs_file = fopen(filesystem_path, "rb");
    if (!fs_file) {
        printf("Error: Unable to open filesystem at %s\n", filesystem_path);
        return;
    }
    
    // Read the superblock
    ext2_super_block sb;
    fseek(fs_file, EXT2_SUPERBLOCK_OFFSET, SEEK_SET);
    fread(&sb, sizeof(ext2_super_block), 1, fs_file);
    
    // Start from the root directory (inode 2 in EXT2)
    print_directory(fs_file, &sb, 2, 0);
    
    fclose(fs_file);
}

// -------------------------------------------------------------------------------



// PASOS:
// 1. EMEPEZAMOS DESDE LA ROOT COMO SIEMPRE INODE 2
// 2. Divide la ruta en tokens usando '/' como separador ("dir1/dir2/file").
// 3. PARA CADA TOKEN:
//    LEER INODO ACTUAL
//    COMPROBAR SI ES DIRECTORIO (SINO, ERROR Y FUERA)
//    CALCULAR BLOCK SIZE
//    BUSCAR EL TOKEN EN LOS 12 BLOQUES DIRECTOS DEL INODO
//       LEEMOS CADA BLOQUE DE ESOS 12.
//       - POR BLOQUE LEER CADA BLOCK ENTRY:
//           - SI ES NULA (inode == 0 o rec_len == 0) SALTA.
//           - EXTRAER NOMBRE DEL ARCHIVO O DIR.
//           - SI EL NOMBRE DEL ARCHIVO ES COMO EL TOKEN, GUARDA EL INODO Y SALE

// Find a file by path and return its inode number
uint32_t find_file_inode(FILE *fs_file, ext2_super_block *sb, const char *path) {
    // Start from root directory (inode 2)
    uint32_t current_inode = 2;
    
    // Make a copy of path that we can modify
    char *path_copy = strdup(path);
    if (!path_copy) {
        printf("Error: Memory allocation failed\n");
        return 0;
    }
    
    // Skip leading slash
    char *curr_path = path_copy;
    if (*curr_path == '/') curr_path++;
    
    // Tokenize the path
    char *token = strtok(curr_path, "/");
    while (token) {
        ext2_inode *inode = read_inode(fs_file, sb, current_inode);
        if (!inode) {
            free(path_copy);
            return 0;
        }
        
        // Check if current inode is a directory
        if (!(inode->i_mode & EXT2_S_IFDIR)) {
            printf("Error: '%s' is not a directory\n", token);
            free(inode);
            free(path_copy);
            return 0;
        }
        
        uint32_t block_size = 1024 << sb->s_log_block_size;
        uint32_t found_inode = 0;
        
        // Search in direct blocks only (for simplicity)
        for (int i = 0; i < 12 && inode->i_block[i] && !found_inode; i++) {
            char *block_data = (char *)read_block(fs_file, sb, inode->i_block[i]);
            if (!block_data) {
                free(inode);
                free(path_copy);
                return 0;
            }
            
            uint32_t offset = 0;
            while (offset < block_size && !found_inode) {
                ext2_dir_entry *dir_entry = (ext2_dir_entry *)(block_data + offset);
                
                // Skip null entries
                if (dir_entry->inode == 0 || dir_entry->rec_len == 0) {
                    offset += dir_entry->rec_len;
                    continue;
                }
                
                // Extract filename
                char filename[256];
                memcpy(filename, dir_entry->name, dir_entry->name_len);
                filename[dir_entry->name_len] = '\0';
                
                if (strcmp(filename, token) == 0) {
                    found_inode = dir_entry->inode;
                    break;
                }
                
                offset += dir_entry->rec_len;
            }
            
            free(block_data);
        }
        
        free(inode);
        
        if (!found_inode) {
            printf("Error: File or directory '%s' not found\n", token);
            free(path_copy);
            return 0;
        }
        
        current_inode = found_inode;
        token = strtok(NULL, "/");
    }
    
    free(path_copy);
    return current_inode;
}


// PASOS:
// DADO UN INODO, QUE REPRESENTA UN ARCHIVO REGULAR, QUEREMOS LEER SU CONTENIDO
// 1. CALCULAR TAMAÑO DEL BLOQUE PARA SABER CUANDO ACABAMOS DE LEER UN BLOQUE
// 2. MIRAR EL INODE SIZE PARA SABER CUANTO COMO MAX PUEDE PESAR NUESTRA FILE
// 3. MIRAR LOS BLOQUES DIRECTOS A LOS QUE APUNTA EL INODO (DONDE ESTARAN LOS DATOS DEL FILE)
// 4. LEER LOS BYTES DE TODOS ESOS BLOQUES PARA CONSEGUIR ELARCHIVO COMPLETO

// Read the content of a regular file
void read_file_content(FILE *fs_file, ext2_super_block *sb, uint32_t inode_no) {
    ext2_inode *inode = read_inode(fs_file, sb, inode_no);
    if (!inode) return;
    
    // Check if inode is a regular file
    if (!(inode->i_mode & EXT2_S_IFREG)) {
        printf("Error: Not a regular file\n");
        free(inode);
        return;
    }
    
    uint32_t block_size = 1024 << sb->s_log_block_size;
    uint32_t remaining_size = inode->i_size;
    
    // Process direct blocks only (for simplicity)
    for (int i = 0; i < 12 && inode->i_block[i] && remaining_size > 0; i++) {
        char *block_data = (char *)read_block(fs_file, sb, inode->i_block[i]);
        if (!block_data) {
            free(inode);
            return;
        }
        
        uint32_t bytes_to_read = (remaining_size < block_size) ? remaining_size : block_size;
        
        // Output the content
        for (uint32_t j = 0; j < bytes_to_read; j++) {
            putchar(block_data[j]);
        }
        
        remaining_size -= bytes_to_read;
        free(block_data);
    }
    
    free(inode);
}

// GRACIAS A LA FUNCION DE ENCONTRAR EL INNODO DE UN PATH YA SABEMOS EL INDICE DEL INODO DE ESA FILE
// GTRACIAS A LA FUNCION DE READ FILE CONTENT, PODEMOS LEER EL CONTENIDO DE ESA FILE

void ext2_cat(const char *filesystem_path, const char *file_path) {
    if (!is_ext2(filesystem_path)) {
        printf("Error: %s is not an EXT2 filesystem\n", filesystem_path);
        return;
    }
    
    FILE *fs_file = fopen(filesystem_path, "rb");
    if (!fs_file) {
        printf("Error: Unable to open filesystem at %s\n", filesystem_path);
        return;
    }
    
    // Read the superblock
    ext2_super_block sb;
    fseek(fs_file, EXT2_SUPERBLOCK_OFFSET, SEEK_SET);
    fread(&sb, sizeof(ext2_super_block), 1, fs_file);
    
    printf("EXT2 File Contents of '%s' in '%s':\n", file_path, filesystem_path);
    printf("----------------------------------------------\n");
    
    // Find the file by path
    uint32_t file_inode = find_file_inode(fs_file, &sb, file_path);
    if (file_inode) {
        read_file_content(fs_file, &sb, file_inode);
        printf("\n----------------------------------------------\n");
    }
    
    fclose(fs_file);
}
