#ifndef EXT2_H
#define EXT2_H

/**
 * Checks if the given filesystem is an EXT2 filesystem.
 * 
 * @param filesystem_path Path to the filesystem to check
 * @return 1 if the filesystem is EXT2, 0 otherwise
 */
int is_ext2(const char *filesystem_path);

/**
 * Displays information about an EXT2 filesystem.
 * 
 * @param filesystem_path Path to the EXT2 filesystem
 */
void ext2_info(const char *filesystem_path);

/**
 * Displays the directory tree of an EXT2 filesystem.
 * 
 * @param filesystem_path Path to the EXT2 filesystem
 */
void ext2_tree(const char *filesystem_path);

/**
 * Reads and displays the contents of a file in an EXT2 filesystem.
 * 
 * @param filesystem_path Path to the EXT2 filesystem
 * @param file_path Path to the file within the filesystem
 */
void ext2_cat(const char *filesystem_path, const char *file_path);

#endif /* EXT2_H */
