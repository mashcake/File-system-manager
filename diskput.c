#include <sys/stat.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <time.h>
#include <math.h>
#include <string.h>
#include <arpa/inet.h>
#include "p3.h"

unsigned char *seperate(unsigned char *sep, uint8_t cur) {
    int f = cur % 16;
    cur = (int)((float)cur/(float)16); //floor
    int s = cur % 16;
    cur = (int)((float)cur/(float)16);
    int i;
    for (i = 0; i < 4; i++) {
        f = cur % 16;
	cur = (int)((float)cur/(float)16);
	s = cur % 16;
	cur = (int)(float)cur/(float)16; 
	sep[i] = (f * powe(16, (i * 2))) + (s * powe(16, ((i * 2) + 1)));
    }
    return sep;
}

int cel(long int size, int num) {
    float n = (float)size/(float)num;
    int p = (int)n;
    n = n - p;
    if (n != 0) {
        p++;
    }
    return p;
} //floor



uint8_t findFreeFAT(FILE *fp, struct superblock_t super, uint32_t *start, uint32_t curBlock, uint32_t find) {
    int i;
    int j;
    jump(fp, super, *start);
    fseek(fp, (curBlock * 4), SEEK_CUR);
    unsigned char fourByte[4];
    for (i = 0; i < super.fat_block_count; i++) {
        for (j = 0; j < (super.block_size / 4); j++) {
            fread(fourByte, sizeof(fourByte), 1, fp);
	    if (hexconvert(fourByte, 4) == find) {
		fseek(fp, -4, SEEK_CUR);
                return curBlock;
	    }
	    curBlock++;
	}
	*start = nextBlock(fp, super, *start);
    }
    return 0;
}

uint32_t FATsearch(FILE *fp, uint32_t blockNeed, struct superblock_t super) {
    int i;
    uint32_t curBlock = 0;
    uint32_t start = super.fat_start_block;
    jump(fp, super, start);
    for (i = 0; i < blockNeed; i++) {
         curBlock = findFreeFAT(fp, super, &start, curBlock + 1, 0);
	 if (!curBlock) {
             printf("disk full\n");
	     exit(1);
	 }
    }
    return blockNeed;
}

uint8_t FATfill(FILE *fp, uint32_t blockNeed, struct superblock_t super, char *fileD) {
    int i; // sb
    int j;
    uint32_t curBlock = 0;
    uint32_t first = 0;
    uint32_t pre = 0;
    uint32_t cur = 0;
    uint32_t trans;
    uint32_t start = super.fat_start_block;
    uint32_t positionInBlock;
    uint32_t FATblock;
    jump(fp, super, start);
    curBlock = findFreeFAT(fp, super, &start, curBlock + 1, 0);
    positionInBlock = curBlock % (super.block_size / 4);
    FATblock = (int)((float)curBlock/(float)(super.block_size / 4)); //floor
    cur = positionInBlock + (FATblock * super.block_size); //this is all messed up need to find the 
    //actual location of the fat block in bytes somehow ie. fix FATblock
    first = cur;
    unsigned char sep[4];
    unsigned char k[4];
    unsigned char imsodone[4] = "hey";
    for (i = 1; i < blockNeed; i++) { //make smaller mmap with offset at the start of the block?
	pre = cur;
        curBlock = findFreeFAT(fp, super, &start, curBlock + 1, 0);
        positionInBlock = curBlock % (super.block_size / 4);
        FATblock = (int)((float)curBlock/(float)super.block_size / 4);
        cur = positionInBlock + (FATblock * super.block_size); //convert the thing to hex to put into disk?
	//sort out that cur is being printed to the prev part
	//write to FAT
	seperate(sep, cur);
	trans = htonl(cur);
        memcpy(fileD + (pre * 4) + (super.fat_start_block * super.block_size), &trans, sizeof(uint32_t));
        fread(k, sizeof(k), 1, fp);
    }
    pre = cur;
    uint32_t end = 4294967295;
    int a = 1;
    memcpy(fileD + (pre * 4) + (super.fat_start_block * super.block_size), &end, sizeof(uint32_t));
    return first;
}

void FATupdate(FILE *fp, char *fileD, struct superblock_t super, uint32_t newblock, uint32_t start) {
    uint32_t asdf = super.fat_start_block;
    uint32_t bang = findFreeFAT(fp, super, &asdf, 0, start);
    uint32_t pos = bang % (super.block_size / 4);
    bang = (int)((float)bang/(float)(super.block_size / 4));
    bang = pos + (bang * super.block_size);
    newblock = htonl(newblock);
    memcpy(fileD + (bang * 4) + (super.fat_start_block * super.block_size), &newblock, sizeof(uint32_t));
    return;

}

uint32_t findEmpty(uint32_t amount, uint32_t start, struct superblock_t super, 
		FILE *fp, char *fileD, uint32_t u, int root, uint32_t prev) {
    unsigned char buff[1];
    int i;
    int j;
    jump(fp, super, start);
    for (j = 0; j < amount; j++) {
        for (i = 0; i < super.block_size / 64; i++) {
            fread(buff, sizeof(buff), 1, fp);
	    if (buff[0] == 0) {
                fseek(fp, -1, SEEK_CUR);
		return (i * 64) + (start * super.block_size);
	    }
	    fseek(fp, 63, SEEK_CUR);
	}
        start = nextBlock(fp, super, start);
    }
    //extend file
    uint32_t block = FATfill(fp, 1, super, fileD);
    uint32_t amo;
    if (root) {
        super.root_dir_block_count++;
	amo = htonl(super.root_dir_block_count);
	memcpy(fileD + 5, &amo, sizeof(uint32_t));
    } else {
        prev++;
	amo = htonl(prev);
	memcpy(fileD + u + 5, &amo, sizeof(uint32_t));
    }
    FATupdate(fp, fileD, super, block, start);
    return (block * super.block_size);

}
//free
void copyIn(FILE *fp, long long int start, long long int amount, 
		struct superblock_t super, char *nameFile, char *nameGrab, char *prompt) {
    FILE *pf = fopen(nameGrab, "rb");
    int once = fileno(pf);
    struct stat sb;
    if (fstat(once, &sb)) {
        printf("error fetching file size\n");
	exit(1);
    } //no file given
    int fd = fileno(fp);
    struct stat statblock;
    if (fstat(fd, &statblock)) {
        printf("error fetching file size\n");
	exit(1);
    }
    char *fileD = mmap(NULL, statblock.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    char *original = mmap(NULL, sb.st_size, PROT_READ, MAP_PRIVATE, once, 0);
    int a = 1;
    memcpy(fileD, &a, sizeof(int));
    uint32_t blockNeed = cel(sb.st_size, super.block_size);
    uint32_t am = htonl(FATsearch(fp, blockNeed, super)); //check if there is space in disk
    uint32_t firstBlock = FATfill(fp, blockNeed, super, fileD);// fill in FAT with new info
    uint32_t fir = htonl(firstBlock);

    //find out where you are man
    uint32_t useful = 0;
    uint32_t prevamount = 0;
    int root = findDir(prompt, super, fp, &useful);
    if (root == 1) {
        start = super.root_dir_start_block;
	amount = super.root_dir_block_count;
    } else {
        fseek(fp, 1, SEEK_CUR);
        unsigned char buff[4];
        fread(buff, sizeof(buff), 1, fp);
        start = hexconvert(buff, 4);
        fread(buff, sizeof(buff), 1, fp);
        amount = hexconvert(buff, 4);
	prevamount = amount;
    }

    uint32_t off = findEmpty(amount, start, super, fp, fileD, useful, root, prevamount); ///////

    int state = 3;
    memcpy(fileD + off, &state, sizeof(int));
    memcpy(fileD + off + 1, &fir, sizeof(uint32_t));
    memcpy(fileD + off + 5, &am, sizeof(uint32_t));
    uint32_t size = htonl(sb.st_size);
    memcpy(fileD + off + 9, &size, sizeof(uint32_t));
    time_t rawtime;
    struct tm *info;
    time(&rawtime);
    info = localtime(&rawtime);
    uint16_t actualyear = 1900 + info->tm_year;
    actualyear = htons(actualyear);
    memcpy(fileD + off + 13, &actualyear, sizeof(uint16_t));
    int mon = info->tm_mon + 1;
    memcpy(fileD + off + 15, &mon, sizeof(int));
    memcpy(fileD + off + 16, &info->tm_mday, sizeof(int));
    memcpy(fileD + off + 17, &info->tm_hour, sizeof(int));
    memcpy(fileD + off + 18, &info->tm_min, sizeof(int));
    memcpy(fileD + off + 19, &info->tm_sec, sizeof(int));
    memcpy(fileD + off + 20, &actualyear, sizeof(uint16_t));
    memcpy(fileD + off + 22, &mon, sizeof(int));
    memcpy(fileD + off + 23, &info->tm_mday, sizeof(int));
    memcpy(fileD + off + 24, &info->tm_hour, sizeof(int));
    memcpy(fileD + off + 25, &info->tm_min, sizeof(int));
    memcpy(fileD + off + 26, &info->tm_sec, sizeof(int));
    memcpy(fileD + off + 27, nameFile, sizeof(char) * 31);
    int index;
    jump(fp, super, firstBlock);
    start = firstBlock;
    long int count = 0;
    int done = 0;
    unsigned char last[1];
    char asdf = 'a';
    while (!done) {
        for (index = 0; index < super.block_size; index++) {
	    fread(last, sizeof(last), 1, pf);
	    //printf("its here %s\n", last);
               
	    memcpy(fileD + (start * super.block_size) + index, last, sizeof(char));
	    //memcpy(fileD, &asdf, sizeof(char));
            count++;
	    if (count >= sb.st_size) {
                done = 1;
		break;
	    }
        }
	start = nextBlock(fp, super, start);
    }
    //start here, should be pointing at the needed directory at this moment,
    //need to get the start and amoubnt then jump then copy in the file lol
    
    munmap(fileD, statblock.st_size);
    munmap(original, sb.st_size);
    fclose(pf);
    return;
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        printf("incorrect amount of arguements\nformat: ./diskput yourfile.img Name /filepath\n");
	exit(1);
    }
    FILE *fp;
    fp = fopen(argv[1], "rb+");
    if (fp == NULL) {
        printf("fopen error\n");
	exit(1);
    }
    struct superblock_t super = getSuper(fp);
    char *prompt = (char *)emalloc(sizeof(char) * strlen(argv[3]) + 1);
    strncpy(prompt, argv[3], strlen(argv[3]) + 1);
    char *givenName = (char *)emalloc(sizeof(char) * strlen(argv[2]));
    strncpy(givenName, argv[2], strlen(argv[2]));

    char *nameCopy = (char *)emalloc(sizeof(char) * strlen(argv[3]));
    if (prompt[0] != '/') {
        printf("File not found.\n");
	exit(1);
    }
    //printf("%s\n", prompt);
    getLast(prompt, nameCopy);
    prompt[strlen(prompt) - (strlen(nameCopy))] = '\0';

    long long int start = super.root_dir_start_block;
    long long int amount = super.root_dir_block_count;
    copyIn(fp, start, amount, super, nameCopy, givenName, prompt);
    fclose(fp);

    free(prompt);

    free(nameCopy);

    free(givenName);
    return 0;
}
