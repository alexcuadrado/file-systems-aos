#ifndef FAT16_H
#define FAT16_H

/**
 * Checks if the given filesystem is a FAT16 filesystem.
 * 
 * @param filesystem_path Path to the filesystem to check
 * @return 1 if the filesystem is FAT16, 0 otherwise
 */
int is_fat16(const char *filesystem_path);

/**
 * Displays information about a FAT16 filesystem.
 * 
 * @param filesystem_path Path to the FAT16 filesystem
 */
void fat16_info(const char *filesystem_path);

/**
 * Displays the directory tree of a FAT16 filesystem.
 * 
 * @param filesystem_path Path to the FAT16 filesystem
 */
void fat16_tree(const char *filesystem_path);

/**
 * Reads and displays the contents of a file in a FAT16 filesystem.
 * 
 * @param filesystem_path Path to the FAT16 filesystem
 * @param file_path Path to the file within the filesystem
 */
void fat16_cat(const char *filesystem_path, const char *file_path);

#endif /* FAT16_H */
