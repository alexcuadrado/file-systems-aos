#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "ext2.h"
#include "fat16.h"

void print_usage()
{
	printf("Usage: fsutils [OPTION]... <file system>\n\n");
	printf("Options:\n");
	printf("  --info <file system>              Display filesystem information\n");
	printf("  --tree <file system>              Display directory tree structure\n");
	printf("  --cat <file system> <file>        Read and display file contents\n");
}

int main(int argc, char *argv[])
{
	if (argc < 2)
	{
		printf("Error: No parameters provided.\n");
		print_usage();
		return 1;
	}
	if (strcmp(argv[1], "--info") == 0)
	{
		if (argc != 3)
		{
			printf("Error: '--info' requires 1 additional parameter (file system).\n");
			print_usage();
			return 1;
		}
		
		// Check filesystem type and show appropriate information
		if (is_ext2(argv[2]))
		{
			ext2_info(argv[2]);
		}
		else if (is_fat16(argv[2]))
		{
			fat16_info(argv[2]);
		}
		else
		{
			printf("Error: Unknown filesystem type for '%s'.\n", argv[2]);
			return 1;
		}
	}
	else if (strcmp(argv[1], "--tree") == 0)
	{
		if (argc != 3)
		{
			printf("Error: '--tree' requires 1 additional parameter (file system).\n");
			print_usage();
			return 1;
		}
		
		// Check filesystem type and show appropriate tree structure
		if (is_ext2(argv[2]))
		{
			ext2_tree(argv[2]);
		}
		else if (is_fat16(argv[2]))
		{
			fat16_tree(argv[2]);
		}
		else
		{
			printf("Error: Unknown filesystem type for '%s'.\n", argv[2]);
			return 1;
		}
	}
	else if (strcmp(argv[1], "--cat") == 0)
	{
		if (argc != 4)
		{
			printf("Error: '--cat' requires 2 additional parameters (file system and file).\n");
			print_usage();
			return 1;
		}
		
		// Check filesystem type and show appropriate file contents
		if (is_ext2(argv[2]))
		{
			ext2_cat(argv[2], argv[3]);
		}
		else if (is_fat16(argv[2]))
		{
			fat16_cat(argv[2], argv[3]);
		}
		else
		{
			printf("Error: Unknown filesystem type for '%s'.\n", argv[2]);
			return 1;
		}
	}
	else
	{
		printf("Error: Unknown parameter '%s'.\n", argv[1]);
		print_usage();
		return 1;
	}

	return 0;
}