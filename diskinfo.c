#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <time.h>
#include <math.h>
#include <string.h>
#include "p3.h"

void FATthings(struct superblock_t super, FILE *fp);

void printInfo(struct superblock_t super, FILE *fp) {
    printf("Super block information\n");
    printf("Block size: %d\n", super.block_size);
    printf("Block count: %d\n", super.file_system_block_count);
    printf("FAT starts: %d\n", super.fat_start_block);
    printf("FAT blocks: %d\n", super.fat_block_count);
    printf("Root directory starts: %d\n", super.root_dir_start_block);
    printf("Root directory blocks: %d\n\n", super.root_dir_block_count);

    printf("FAT information\n");
    FATthings(super, fp);
    return;
}

void FATthings(struct superblock_t super, FILE *fp) {
    fp = jump(fp, super, super.fat_start_block);
    unsigned char fourByte[4];
    int FATloop = (super.fat_block_count * (super.block_size / 4));
    int i;
    int reserved = 0;
    int allocated = 0;
    long long int tell;
    for (i = 0; i < FATloop; i++) {
        fread(fourByte, sizeof(fourByte), 1, fp);
        tell = hexconvert(fourByte, 4);
        //printf("tell: %d Bytes: %s\n", tell, fourByte);
	if (tell == 1) {
            reserved++;
	} else if (tell != 0) {
            allocated++;
	}
    }
    printf("Free blocks: %d\n", (super.fat_block_count * (super.block_size / 4)) - (reserved + allocated));
    printf("Reserved blocks: %d\n", reserved);
    printf("Allocated blocks: %d\n", allocated);
    return;
}
//256
int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("incorrect amount of arguements\nformat: ./diskinfo yourfile.img\n");
	exit(1);
    }
    FILE *fp;
    fp = fopen(argv[1], "rb");
    if (fp == NULL) {
        printf("fopen error\n");
	exit(1);
    }
    //findDir
    struct superblock_t super = getSuper(fp);
    printInfo(super, fp);
    fclose(fp);

    return 0;
}
