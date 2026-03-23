#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

//free
//super block
struct __attribute__((__packed__)) superblock_t {
    uint8_t fs_id[8];
    uint16_t block_size;
    uint32_t file_system_block_count;
    uint32_t fat_start_block;
    uint32_t fat_block_count;
    uint32_t root_dir_start_block;
    uint32_t root_dir_block_count;
};

//time and date
struct __attribute__((__packed__)) dir_entry_timedate_t {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
};

//directory
struct __attribute__((__packed__)) dir_entry_t {
    uint8_t status;
    uint32_t starting_block;
    uint32_t block_count;
    uint32_t size;
    struct dir_entry_timedate_t create_time;
    struct dir_entry_timedate_t modify_time;
    uint8_t filename[31];
    uint8_t unused[6];
};


void *emalloc(size_t n) {
    void *p;
    p = malloc(n);
    if (p == NULL) {
        printf("malloc error\n");
	exit(1);
    }
    return p;
}

long long int powe(int num, int power) {
    long long int out = 1;
    int i;
    for (i = 0; i < power; i++) {
        out = out * num;
    }
    return out;
}

long long int hexconvert(char *num, int len) {
    int i;
    long long int out = 0;
    long long int power;
    int j = 0;
    for (i = len - 1; i >= 0; i--) {
        power = powe(16, i * 2);
	out += (uint8_t)num[j] * power;
	//printf("%d: %d  power: %d  num: %d\n", j, out, power, num[j]);
	j++;
    }
    return out;
}

struct superblock_t getSuper(FILE *fp) {
    struct superblock_t super;
    unsigned char twoByte[2];
    unsigned char fourByte[4];
    unsigned char eightByte[8];

    fseek(fp, 0, SEEK_SET);
    fread(eightByte, sizeof(eightByte), 1, fp);
    int i;
    for (i = 0; i < 8; i++) {
        memcpy(&super.fs_id[i], &eightByte[i], 10);
    }

    fread(twoByte, sizeof(twoByte), 1, fp);
    super.block_size = hexconvert(twoByte, 2);

    fread(fourByte, sizeof(fourByte), 1, fp);
    super.file_system_block_count = hexconvert(fourByte, 4);
    
    fread(fourByte, sizeof(fourByte), 1, fp);
    super.fat_start_block = hexconvert(fourByte, 4);

    fread(fourByte, sizeof(fourByte), 1, fp);
    super.fat_block_count = hexconvert(fourByte, 4);

    fread(fourByte, sizeof(fourByte), 1, fp);
    super.root_dir_start_block = hexconvert(fourByte, 4);

    fread(fourByte, sizeof(fourByte), 1, fp);
    super.root_dir_block_count = hexconvert(fourByte, 4);
    return super;
}

struct dir_entry_timedate_t getTimeDate(char *in) {
    struct dir_entry_timedate_t n;
    n.year = ((uint8_t)in[0] * 256) + (uint8_t)in[1];
    n.month = (uint8_t)in[2];
    n.day = (uint8_t)in[3];
    n.hour = (uint8_t)in[4];
    n.minute = (uint8_t)in[5];
    n.second = (uint8_t)in[6];
    return n;
}

FILE *jump(FILE *fp, struct superblock_t super, uint32_t block) {
    int skip;
    skip = block * super.block_size;
    //printf("skip: %d block: %d\n", skip, block);
    fseek(fp, skip, SEEK_SET);

    return fp;
}

int tokenize(char *input, char **words) {
    char *t;
    int num = 0;
    t = strtok(input, "/");
    while (t != NULL) {
        words[num] = t;
	num++;
	t = strtok(NULL, "/");
    }
    return num;
}

int getLast(char *in, char *shell) {
    int len = strlen(in);
    char **words = (char **)emalloc((sizeof(char *) * len) + 1);
    char *copy = (char *)emalloc((sizeof(char) * len) + 1);
    strncpy(copy, in, len + 1);
    int total = tokenize(copy, words);
    if (total == 0) {
        printf("File not found.\n");
	exit(1);
    }
    strncpy(shell, words[total - 1], len);
    free(words);
    free(copy);
    return 0;
}

long long int nextBlock(FILE *fp, struct superblock_t super, long long int start) {
    /*
     * returns the start of the number of the next block and moves fp to the block
     */
    unsigned char fourByte[4];
    jump(fp, super, super.fat_start_block);
    fseek(fp, start * 4, SEEK_CUR); //go to cur block location in fat
    fread(fourByte, sizeof(fourByte), 1, fp); 
    start = hexconvert(fourByte, 4); //set new block
    jump(fp, super, start);
    return start;
}
//128
uint32_t findFile(char *fileName, long long int amount, long long int start, struct superblock_t super, FILE *fp) {
    //return FILE * at the start of the found file in the current file. findDir extracts the start block and amount
    unsigned char nameBuff[31];
    unsigned char fourByte[4];
    int i;
    int j;
    jump(fp, super, start);
    for (j = 0; j < amount; j++) {
	fseek(fp, 27, SEEK_CUR);
        for (i = 0; i < (super.block_size / 64); i++) {
            //check names in directory
            fread(nameBuff, sizeof(nameBuff), 1, fp);
	    if (!strcmp(fileName, nameBuff)) {
		fseek(fp, -58, SEEK_CUR);
                return (i * 64) + (start * super.block_size);
	    }
	    fseek(fp, 33, SEEK_CUR);
        }
        start = nextBlock(fp, super, start);
	//jump to FAT, go to current block entry, find next, update current block entry, go to new block
    }
    return 0;
}

int findDir(char *in, struct superblock_t super, FILE *fp, uint32_t *neverendingassignment) {
    if (in[0] != '/') {
        printf("File not found.\n");
        exit(1);
    }
    char **words = (char **)emalloc(sizeof(char *) * strlen(in));
    int total = tokenize(in, words);
    if (total == 0) {
        return 1;
    }
    // loop through words, call findFile with each word, findFile returns block with name of the file
    //jump(fp, super, super.root_dir_start_block);
    fseek(fp, 27, SEEK_CUR);
    long long int start = super.root_dir_start_block;
    long long int amount = super.root_dir_block_count;
    int i;
    unsigned char startraw[4];
    unsigned char amountraw[4];
    unsigned char dirCheck[1];
    long long int c;
    int success;
    for (i = 0; i < total; i++) {
        success = findFile(words[i], amount, start, super, fp);
	*neverendingassignment = success;
	if (!success) {
            printf("File not found.\n");
	    exit(1);
	}
	if (i == total - 1) {
            break;
	}
	fread(dirCheck, sizeof(dirCheck), 1, fp);
        c = hexconvert(dirCheck, 1);
	if (c == 2 || c == 3 || c == 10 || c == 11) {
            printf("File not found.\n");
	    exit(1);
	}
	//fseek(fp, 1, SEEK_CUR);
	fread(startraw, sizeof(startraw), 1, fp);
	fread(amountraw, sizeof(amountraw), 1, fp);
	start = hexconvert(startraw, 4);
	amount = hexconvert(amountraw, 4);
    }

    //jump(fp, super, start);
    free(words); // maybe need to free every individual word idk
    return 0;
}
