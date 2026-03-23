#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <time.h>
#include <math.h>
#include <string.h>
#include "p3.h"

void shame(struct dir_entry_timedate_t t) {
    printf("%d/", t.year);
    if (t.month < 10) {
        printf("0%d/", t.month);
    } else {
        printf("%d/", t.month);
    }

    if (t.day < 10) {
        printf("0%d ", t.day);
    } else {
        printf("%d ", t.day);
    }

    if (t.hour < 10) {
        printf("0%d:", t.hour);
    } else {
        printf("%d:", t.hour);
    }
    if (t.minute < 10) {
        printf("0%d:", t.minute);
    } else {
        printf("%d:", t.minute);
    }

    if (t.second < 10) {
        printf("0%d\n", t.second);
    } else {
        printf("%d\n", t.second);
    }
    return;
}	

void readDir(FILE *fp, int start, int amount, struct superblock_t super) {
    jump(fp, super, start);
    int i;
    int j;
    unsigned char oneByte[1];
    unsigned char fourByte[4];
    unsigned char sevenByte[7];
    unsigned char bigByte[31];
    struct dir_entry_timedate_t timedate;
    long long int c;
    for (i = 0; i < amount; i++) {
        for (j = 0; j < 8; j++) {
            fread(oneByte, sizeof(oneByte), 1, fp);
	    c = hexconvert(oneByte, 1);
	    if (c != 0) {
	        if (c == 2 || c == 3 || c == 10 || c == 11) {
                    printf("F ");
	        } else {
                    printf("D ");
	        }

	        fseek(fp, 8, SEEK_CUR);
                fread(fourByte, sizeof(fourByte), 1, fp);
	        printf("%10lld ", hexconvert(fourByte, 4));
	        fread(sevenByte, sizeof(sevenByte), 1, fp);
	        timedate = getTimeDate(sevenByte);
	        fseek(fp, 7, SEEK_CUR);

	        fread(bigByte, sizeof(bigByte), 1, fp);
	        printf("%30s ", bigByte);
	        shame(timedate);
	        fseek(fp, 6, SEEK_CUR);
	    } else {
                fseek(fp, 63, SEEK_CUR);
	    }
	}
	start = nextBlock(fp, super, start);
    }
    return;
}
//findDir
int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("incorrect amount of arguements\nformat: ./disklist yourfile.img /directory\n");
	exit(1);
    }
    FILE *fp;
    fp = fopen(argv[1], "rb");
    if (fp == NULL) {
        printf("fopen error\n");
	exit(1);
    }
    //256
    struct superblock_t super = getSuper(fp);
    char *prompt = (char *)emalloc(sizeof(char) * strlen(argv[2]));
    strncpy(prompt, argv[2], strlen(argv[2]) + 1);
    uint32_t boo = 0;
    int root = findDir(prompt, super, fp, &boo); //gets back fp at requested directory
    //make function to parse through directory and print info
    unsigned char check[1];
    unsigned char startRaw[4];
    unsigned char amountRaw[4];
    long long int start;
    long long int amount;
    if (!root) {
        fread(check, sizeof(check), 1, fp);
        long long int c = hexconvert(check, 1);
        if (c == 2 || c == 3 || c == 10 || c == 11) {
            printf("File not found.\n");
	    exit(1);
        }
        fread(startRaw, sizeof(startRaw), 1, fp);
        fread(amountRaw, sizeof(amountRaw), 1, fp);
        start = hexconvert(startRaw, 4);
        amount = hexconvert(amountRaw, 4);
    } else {
        start = super.root_dir_start_block;
	amount = super.root_dir_block_count;
    } 
    readDir(fp, start, amount, super);
    
    fclose(fp);
    free(prompt);

    return 0;
}
