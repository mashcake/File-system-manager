#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <time.h>
#include <math.h>
#include <string.h>
#include "p3.h"
//findDir 128 block_count
void copyOut(FILE *fp, long long int start, long long int amount, 
		struct superblock_t super, char *nameFile, char *nameOut) {
    int success = findFile(nameFile, amount, start, super, fp);
    if (!success) {
        printf("File not found.\n");
	exit(1);
    }
    unsigned char startRaw[4];
    unsigned char amountRaw[4];
    unsigned char sizeRaw[4];
    uint32_t size;
    fseek(fp, 1, SEEK_CUR);
    fread(startRaw, sizeof(startRaw), 1, fp);
    fread(amountRaw, sizeof(amountRaw), 1, fp);
    fread(sizeRaw, sizeof(sizeRaw), 1, fp);
    start = hexconvert(startRaw, 4);
    amount = hexconvert(amountRaw, 4);
    size = hexconvert(sizeRaw, 4);
    jump(fp, super, start);
    int j;
    int i;
    FILE *fout;
    uint32_t byteOut = 0;
    unsigned char fourByte[1];
    fout = fopen(nameOut, "wb");
    if (fout == NULL) {
        printf("fopen error\n");
	exit(1);
    }
    for (j = 0; j < amount; j++) {
	for (i = 0; i < super.block_size; i++) { //512
	    fread(fourByte, sizeof(fourByte), 1, fp);
	    fwrite(fourByte, sizeof(fourByte), 1, fout);
	    byteOut++;
	    if (byteOut >= size) {
		//printf("done!\n");
		fclose(fout);
                return;
	    }
	} //findFile
        start = nextBlock(fp, super, start);
    }
    //printf("shouldnt be here\n");
    fclose(fout);
    return;
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        printf("incorrect amount of arguements\nformat: ./diskget yourfile.img /filepath Name\n");
	exit(1);
    }
    FILE *fp;
    fp = fopen(argv[1], "rb");
    if (fp == NULL) {
        printf("fopen error\n");
	exit(1);
    }
    
    struct superblock_t super = getSuper(fp);
    char *prompt = (char *)emalloc(sizeof(char) * strlen(argv[2]) + 1);
    strncpy(prompt, argv[2], strlen(argv[2]) + 1);
    if (prompt[0] != '/') {
        printf("File not found.\n");
	exit(1);
    }
    char *copyName = (char *)emalloc(sizeof(char) * strlen(argv[3]) + 1);
    strncpy(copyName, argv[3], strlen(argv[3]) + 1);
    char *nameActual = (char *)emalloc(sizeof(char) * strlen(argv[2]) + 1);
    getLast(prompt, nameActual);
    prompt[strlen(prompt) - (strlen(nameActual))] = '\0';
    //printf("prompt: %s length: %ld name extract: %s\n", prompt, strlen(nameActual), nameActual);
    uint32_t boo = 0;
    int root = findDir(prompt, super, fp, &boo); //gets back fp at requested directory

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

    copyOut(fp, start, amount, super, nameActual, copyName);
    
    fclose(fp);
    free(prompt);
    free(copyName);
    free(nameActual);
    return 0;
}
