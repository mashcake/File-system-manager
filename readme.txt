I decided to write each part in a seperate c file that all use the p3.h header file for shared structures and functions.

diskinfo:
open disk file and fill the super block struct
print out super block info
read entire FAT and tally how many blocks are reserved and allocated
print FAT results

disklist:
open disk file 
split the directory path and search for the directory
look through the directory, if the entry contains a file print it

diskget:
open disk file
split directory path and search for the directory
search each file name in directory for the given name
open output file
write each byte to the outputfile

diskput:
open disk file
split directory path and search for directory
open other file
check fat if there is enough space
go back through the fat and allocate the needed blocks for the file size, saving the first block
go to the directory and input the file information
jump to the files block and copy over the file
