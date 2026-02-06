/*
 *  AS Server
 */
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <ctype.h>
#include <dirent.h>
#include "directories.h"
#include <errno.h>
#include <time.h>

#define PORT "58011"
#define USER_ID_SIZE 6
#define MAX_LOGIN_USERS 100
#define MAX_BUFFER_SIZE (10*1024*1024)
#define BUFFER_INCREMENT 1024

typedef struct {
   int n_bids;
   char uid[50][9];
   int value[50];
   char bid_datetime[50][72];
   long bid_sec_time[50];
} BIDLIST;

bool verbose = false;
char* ASport = NULL; 

char loggedInUsers[MAX_LOGIN_USERS][USER_ID_SIZE];
int curr_aid = 0;




/*----------------------------DIRECTORIES MANIPULATION------------------------*/
int check_file_existence(const char *directory, const char *filename) {
    char path[256];  // Adjust the size based on your needs
    snprintf(path, sizeof(path), "%s/%s", directory, filename);

    FILE *file = fopen(path, "r");

    if (file != NULL) {
        fclose(file);
        return 1;  // File exists
    } else {
        return 0;  // File does not exist
    }
}

int is_directory_empty(const char *path) {
    DIR *dir = opendir(path);

    if (dir == NULL) {
        perror("Unable to open directory");
        return -1; // Error opening directory
    }

    struct dirent *entry;

    // Read entries until a non-special entry is found or the end of the directory is reached
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
            // Found a non-special entry, the directory is not empty
            closedir(dir);
            return 0; // Directory is not empty
        }
    }

    // If we reached here, the directory is empty
    closedir(dir);
    return 1; // Directory is empty
}

void remove_all_directories(const char* root_directory) {
    DIR* dir = opendir(root_directory);
    struct dirent* entry;

    if (!dir) {
        perror("Error opening directory");
        return;
    }

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
            char path[512];  // Adjust the size as needed
            snprintf(path, sizeof(path), "%s/%s", root_directory, entry->d_name);
            write(1, path, strlen(path)); write(1, "\n", 1);

            struct stat statbuf;
            if (stat(path, &statbuf) == -1) {
                perror("Error getting file status");
                continue;
            }

            if (S_ISDIR(statbuf.st_mode)) {
                remove_all_directories(path);  // Recursive call for subdirectories
                if (rmdir(path) == -1) {
                    perror("Error removing directory");
                }
            }
        }
    }

    closedir(dir);
    rmdir(root_directory);
}

void deleteDirectory(const char *path) {
    DIR *dir = opendir(path);
    struct dirent *entry;

    if (!dir) {
        perror("Error opening directory");
        return;
    }

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
            char fullPath[512];
            snprintf(fullPath, sizeof(fullPath), "%s/%s", path, entry->d_name);

            if (entry->d_type == DT_DIR) {
                // Recursive call for directories
                deleteDirectory(fullPath);
            } else {
                // Delete files
                if (unlink(fullPath) != 0) {
                    perror("Error deleting file");
                }
            }
        }
    }
    closedir(dir);

    // Delete the empty directory after its contents have been deleted
    if (rmdir(path) != 0) {
        perror("Error deleting directory");
    }
}


void dir_init(){
    // Specify the root directory for your server
    const char* rootDirectory = "ASDIR";
    
    if (access(rootDirectory, F_OK) != -1) {
        deleteDirectory(rootDirectory);
    }

    // Attempt to create the root directory
    if (mkdir(rootDirectory, 0700) == -1 && errno != EEXIST) {
        perror("Error creating root directory");
    }

    // Specify the subdirectories you need
    const char* usersDirectory = "ASDIR/USERS";

    // Attempt to create the USERS directory
    if (mkdir(usersDirectory, 0700) == -1 && errno != EEXIST) {
        perror("Error creating USERS directory");
    }

    // Specify the subdirectories you need
    const char* actionsDirectory = "ASDIR/AUCTIONS";

    // Attempt to create the USERS directory
    if (mkdir(actionsDirectory, 0700) == -1 && errno != EEXIST) {
        perror("Error creating AUCTIONS directory");
    }

    chdir(rootDirectory);

}

/*-------------------------------INITIAL PARSE--------------------------------*/
void parse_arguments(int argc, char *argv[]) {

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-p") == 0) {
            if (i + 1 < argc) {
                ASport = argv[i + 1];
                i++; // Skip the next argument
            } else {
                fprintf(stderr, "Error: Missing value for ASport\n");
                exit(EXIT_FAILURE);
            }
        }
        else if (strcmp(argv[i], "-v") && i == (argc-1)) {
            verbose = true;
        } 
        else {
            fprintf(stderr, "Error: Unknown option %s\n", argv[i]);
            exit(EXIT_FAILURE);
        }
    }
}
/*----------------------------------------------------------------------------*/

void remove_command(char* input, const char* command) {
    // Find the position of command in the input
    char* command_position = strstr(input, command);

    if (command_position != NULL) {
        // Calculate the length to remove command
        size_t command_length = strlen(command);

        // Remove command from the string
        memmove(command_position, command_position + command_length, strlen(command_position + command_length) + 1);
    }
}

/*-------------------------------COMMANDS PARSE--------------------------------*/

char* only_command(const char* str) {
    // Find the length of the first word
    int length = 0;
    while (str[length] != ' ' && str[length] != '\0') {
        length++;
    }

    // Allocate memory for the first word
    char* command = (char*)malloc((length + 1) * sizeof(char));

    // Copy the first word into the new string
    strncpy(command, str, length);
    command[length] = '\0';

    return command;
}

/*-----------------------------------AUX--------------------------------------*/
int is_all_digits(const char *word) {
    while (*word != '\0') {
        if (!isdigit(*word)) {
            return 0; // Not a digit
        }
        word++;
    }
    return 1; // All characters are digits
}

int is_alphanumeric(const char *word) {

    while (*word != '\0') {
        if (!isalnum(*word)) {
            return 0; // Not alphanumeric
        }
        word++;
    }
    return 1; // Exactly 8 alphanumeric characters
}
/*--------------------------------FUNCTIONS-----------------------------------*/
void free_v(char* pointer){
    if(pointer != NULL) free(pointer);
}

int verify_log(char* word, int i_word){
    if(i_word == 0){ 
        if(strlen(word) > 6 || !is_all_digits(word))
            return 0;
        return 1;
    }else if(i_word == 1){
        if(strlen(word) > 8 || !is_alphanumeric(word))
            return 0;
        return 1;
    }else{
        return 0;
    }
}


int fileExists(char* path){
    return access(path, F_OK) != -1;
}

int isLoggedIn(char* uid){
    char uidPath[45];
    sprintf(uidPath, "USERS/%s/%s_login.txt", uid, uid);
    return fileExists(uidPath);
}


int firstTimeUser(char* uid){
    char uidPath[45];
    sprintf(uidPath, "USERS/%s/%s_pass.txt", uid, uid);
    return !fileExists(uidPath);
}

int isRenewedUser(char* uid){
    char uidPath[45];
    sprintf(uidPath, "USERS/%s/HOSTED", uid);
    return access(uidPath ,F_OK) != -1;
}

/*-------------------READ IMAGES-------------------*/

long calculateFileSize(const char *filename) {
    FILE *file = fopen(filename, "rb");
    if (file == NULL) {
        perror("Error opening file (size)");
        exit(EXIT_FAILURE);
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);

    fclose(file);

    return size;
}

// Function to read file contents
int readFileContents(const char *filename, char **buffer, long fileSize) {
    FILE *file = fopen(filename, "rb");
    if (file == NULL) {
        perror("Error opening file (reading)");
        return 0;
    }

    *buffer = malloc(fileSize);
    if (*buffer == NULL) {
        perror("Error allocating memory");
        return 0;
    }

    fread(*buffer, 1, fileSize, file);
    fclose(file);

    return 1;
}

/*-------------------------------------------------*/

int login(char* input) {
    char uid[8], pass[10], _pass[10];
    char login_name[45];
    FILE *fp;
    int ret;
    int res=1;

    sscanf(input, "%s %s", uid, pass);

    if (strlen(uid) != 6 || strlen(pass) != 8 || is_all_digits(uid) || !is_alphanumeric(pass)) {perror("Incorrect format of UID and/or Password"); return 0;}

    if (isLoggedIn(uid)) {write(2, "[+] User already logged in.\n", 28); return 0;}

    if (firstTimeUser(uid)){
        res=2;
        
        if(!isRenewedUser(uid)){
            sprintf(login_name, "USERS/%s", uid);
            ret = mkdir(login_name, 0700);
            
            if (ret == -1) {write(2, "Error Dumb Man in DIR\n", 22); return 0;}

        sprintf(login_name, "USERS/%s/HOSTED", uid);
        ret = mkdir(login_name, 0700);
        if (ret == -1) {perror("Error Dumb Man in DIR\n"); return 0;}

        sprintf(login_name, "USERS/%s/BIDDED", uid);
        ret = mkdir(login_name, 0700);
        if (ret == -1) {perror("Error Dumb Man in DIR\n"); return 0;}
        }

        sprintf(login_name, "USERS/%s/%s_pass.txt", uid, uid);
        fp = fopen(login_name, "w");
        if (fp == NULL) {perror("Error Dumb Man on PW\n"); return 0;}
        fprintf(fp, "%s", pass);

        fclose(fp);
    
    } else {
        sprintf(login_name, "USERS/%s/%s_pass.txt", uid, uid);
        fp = fopen(login_name, "r");
        if (fp == NULL) {perror("Error Dumb Man on PW"); return 0;}
        fscanf(fp, "%s", _pass);
        fclose(fp);
        if (strcmp(pass, _pass) != 0) {write(2, "[+] Wrong Password\n", 19); return 0;}
    }
    
    CreateLogin(uid);
    return res;
}

int logout(char* input){
    char uid[8], pass[10];
    sscanf(input, "%s %s", uid, pass);

    if(!isLoggedIn(uid)) return 0;

    if (firstTimeUser(uid)) return 2;

    char uidPath[50];
    FILE *fp;

    sprintf(uidPath, "USERS/%s/%s_login.txt", uid, uid);
    if(remove(uidPath)!=0){perror("Error Dumb Man in LOGIN"); return 0;}

    return 1;  
}


int unregister(char* input){
    char uid[8], pass[10];
    sscanf(input, "%s %s", uid, pass);
    
    if (firstTimeUser(uid)) return 2;

    if(!isLoggedIn(uid)) return 0;

    char uidPath[45];

    sprintf(uidPath, "USERS/%s/%s_login.txt", uid, uid);
    if(remove(uidPath)!=0){perror("Error while creating login file"); return 0;}

    sprintf(uidPath, "USERS/%s/%s_pass.txt", uid, uid);
    if(remove(uidPath)!=0){perror("Error while creating login file"); return 0;}

    return 1;
}

char* getCurrentTime() {
    time_t full_time, secondsFrom1970;
    struct tm *current_time;
    char* time_str = (char*)malloc(20 * sizeof(char));;

    time(&full_time); // Get current time in seconds starting at 1970
    secondsFrom1970 = full_time;
    current_time = gmtime(&full_time); // Convert time to YYYY-MM-DD HH:MM:SS

    sprintf(time_str, "%4d-%02d-%02d %02d:%02d:%02d %ld",
            current_time->tm_year + 1900, current_time->tm_mon + 1, current_time->tm_mday,
            current_time->tm_hour, current_time->tm_min, current_time->tm_sec, secondsFrom1970);

    return time_str;
}


int open_auction(char* input) {
    char uid[8], pass[10], file_path[45], asset_fname[128], name[12];
    int ret, res=1, timeactive,  aid;
    float start_value;
    long Fsize;
    char Fname[26], fileSizeChar[8];

    sscanf(input, " %s %s %s %6f %d %s %ld ", uid, pass, name, &start_value, &timeactive, Fname, &Fsize);
    
    sprintf(fileSizeChar,"%ld", Fsize);
    const char *FdataStart = strstr(input, fileSizeChar) + strlen(fileSizeChar) + 1;  // Skip the space after Fname


    if(!isLoggedIn(uid)) {write(2, "[+] User not logged in.\n", 24); return 0;}
    if (firstTimeUser(uid)) res=2;

    aid = curr_aid++;
    
    sprintf(file_path, "AUCTIONS/%03d", aid);
    ret = mkdir(file_path, 0700);
    if (ret == -1) {perror("Failed to create directory"); return 0;}

    sprintf(file_path, "AUCTIONS/%03d/BIDS", aid);
    ret = mkdir(file_path, 0700);
    if (ret == -1) {perror("Failed to create directory"); return 0;}

    sprintf(file_path, "AUCTIONS/%03d/START_%03d.txt", aid, aid);
    FILE *fp = fopen(file_path, "w");
    if (fp == NULL) {perror("Failed to open file"); return 0;}
    char* startTime = getCurrentTime();
    fprintf(fp, "%s %s %s %6f %d %s", uid, name, Fname, start_value, timeactive, startTime);
    fclose(fp);

    sprintf(file_path, "USERS/%s/HOSTED/%03d.txt", uid, aid);
    fp = fopen(file_path, "w");
    if (fp == NULL) {perror("Failed to open file"); return 0;}
    fprintf(fp, "%s %s", name, startTime);
    free(startTime);
    fclose(fp);

    sprintf(file_path, "AUCTIONS/%03d/%s", aid, Fname);
    FILE *imageFile = fopen(file_path, "wb");
    if (imageFile == NULL) {
        perror("Error opening image file");
        return 0;
    }
    
    fwrite(FdataStart, 1, Fsize+1, imageFile);
    fclose(imageFile);

    return res;
}


int close_auction(char* input) {
    char uid[8], pass[10];
    int aid;

    sscanf(input, " %s %s %d", uid, pass, &aid);

    if(!isLoggedIn(uid)) {perror("Not Logged in"); return 2;}

    char file_path[45];

    sprintf(file_path, "AUCTIONS/%03d", aid);
    if(!fileExists(file_path)) {perror("Auction does not exist"); return 3;}

    sprintf(file_path, "USERS/%s/HOSTED/%03d.txt", uid, aid);
    if(!fileExists(file_path)) {perror("Auction does not belong to user"); return 4;}

    sprintf(file_path, "AUCTIONS/%03d/END_%03d.txt", aid, aid);
    if(fileExists(file_path)) {perror("Auction is already closed"); return 0;}

    char line[128];

    sprintf(file_path, "AUCTIONS/%03d/START_%03d.txt", aid, aid);
    FILE *sf = fopen(file_path, "r");   // Open Start file
    if (sf == NULL) {perror("Error opening file"); return 1;}

    fgets(line, sizeof(line), sf);
    fclose(sf);

    time_t startSeconds;
    sscanf(line, "%*s %*s %*s %*f %*d %*s %ld", &startSeconds);
    
    sprintf(file_path, "AUCTIONS/%03d/END_%03d.txt", aid, aid);
    FILE *ef = fopen(file_path, "w");
    if(ef == NULL) {perror("Failed to create End file"); return 0;}
    
    char* time = getCurrentTime();
    time_t seconds;
    char timeinYMD[22];
    sscanf(time, "%s %ld", timeinYMD, &seconds);
    seconds -= startSeconds;

    fprintf(ef, "%s %ld", timeinYMD, seconds);

    fclose(ef);
    free(time);

    return 1;
}

float findHighestBid(const char *auctionPath) {
    DIR *dir;
    struct dirent *entry;
    float highestBid = 0.0;

    dir = opendir(auctionPath);
    if (dir == NULL) {
        perror("Error opening directory");
        exit(EXIT_FAILURE);
    }

    while ((entry = readdir(dir)) != NULL) {
        // Skip directories and files starting with '.'
        if (entry->d_type == DT_REG && entry->d_name[0] != '.') {
            // Extract bid value from the file name
            float currentBid = atof(entry->d_name);
            
            // Compare with the current highest bid
            if (currentBid > highestBid) {
                highestBid = currentBid;
            }
        }
    }

    closedir(dir);
    return highestBid;
}


int bid_on_auction(char* input) {
    char uid[8], pass[10];
    int aid;
    float value;

    sscanf(input, " %s %s %d %f", uid, pass, &aid, &value);

    if(!isLoggedIn(uid)) {perror("Not Logged in"); return 2;}

    char path[45];

    sprintf(path, "AUCTIONS/%03d", aid);
    if(!fileExists(path)) {perror("Auction does not exist"); return 0;}

    sprintf(path, "AUCTIONS/%03d/END_%03d.txt", aid, aid);
    if(fileExists(path)) {perror("Auction not active"); return 0;}

    sprintf(path, "USERS/%s/HOSTED/%03d.txt", uid, aid);
    if(fileExists(path)) {perror("User bidded on own Auction"); return 3;}

    sprintf(path, "AUCTIONS/%03d", aid);
    if(value <= findHighestBid(path)) {perror("Value lower than current  highest bid"); return 4;}

    char line[128];

    sprintf(path, "AUCTIONS/%03d/START_%03d.txt", aid, aid);
    FILE *sf = fopen(path, "r");   // Open Start file
    if (sf == NULL) {perror("Error opening file"); return 1;}

    fgets(line, sizeof(line), sf);
    fclose(sf);

    time_t startSeconds;
    sscanf(line, "%*s %*s %*s %*f %*d %*s %ld", &startSeconds);

    sprintf(path, "AUCTIONS/%03d/BIDS/%f.txt", aid, value);
    FILE *ef = fopen(path, "w");
    if(ef == NULL) {perror("Failed to create End file"); return 0;}
    
    char* time = getCurrentTime();
    time_t seconds;
    char timeinYMD[22];
    sscanf(time, "%s %ld", timeinYMD, &seconds);
    seconds -= startSeconds;

    char data[50];
    sprintf(data, "%s %f %s %ld", uid, value, timeinYMD, seconds);

    fwrite(data, 1, strlen(data), ef);
    fclose(ef);
    free(time);
    
    return 1;
}


int auctions_n_bids(char* input, char* output, char* type) {
    char uid[8], file_path[45];
    sscanf(input, "%s", uid);
    if(strlen(uid)<1) return 2;
    if(strcmp(type, "LST") == 0) sprintf(file_path, "AUCTIONS");
    else if(strcmp(type, "LMA") == 0) sprintf(file_path, "USERS/%s/HOSTED", uid);
    else if(strcmp(type, "LMB") == 0) sprintf(file_path, "USERS/%s/BIDS", uid);
    if(is_directory_empty(file_path)) return 0;
    DIR *dir = opendir(file_path);
    if (dir == NULL) {
        perror("Unable to open source directory");
        return 0;
    }
    struct dirent *entry;
    char aid_info[7];
    int n = 0;
    while ((entry = readdir(dir)) != NULL) {
        const char *filename = entry->d_name;
        int aid;
        if(strcmp(type, "LST") == 0) sscanf(filename, "%03d", &aid);
        else sscanf(filename, "%03d.txt", &aid);

        char end_path[45];
        snprintf(end_path, sizeof(end_path), "AUCTIONS/%03d/END_%03d.txt", aid, aid);

        FILE *endFile = fopen(end_path, "r");
        if (endFile != NULL) {
            sprintf(aid_info, " %03d 1", aid);
        } else {
            sprintf(aid_info, " %03d 0", aid);
        }
        aid_info[6] = '\0';
        strcat(output, aid_info);
        n++;
        printf("%d\n",n);
    }
    if (n == 0) return 0;
    return 1;
}

int LoadBid(char *pathname, BIDLIST *list) {
    int n = list->n_bids;
    long fp_size;
    char *fbuffer;
    char bid_path[42];
    char date[11];
    char time[9];
    
    FILE *fp = fopen(pathname, "r");
    if (fp == NULL)
        return 0;

    fseek (fp , 0 , SEEK_END);
    fp_size = ftell (fp);
    rewind(fp);
    fbuffer = (char*) malloc (sizeof(char)*fp_size);

    fgets(fbuffer,fp_size,fp);
    fclose(fp);

    sscanf(fbuffer, "%s %d %s %s %ld", list->uid[n], &list->value[n], date, time, &list->bid_sec_time[n]);
    strcpy(list->bid_datetime[n],date);
    strcat(list->bid_datetime[n]," ");
    strcat(list->bid_datetime[n],time);
    list->n_bids++;
    return 1;
}

int GetBidList(int aid, BIDLIST *list) {
    struct dirent **filelist;
    int entries, n_bids, len;
    char dirname[20];
    char pathname[32];
    char fname[11];

    sprintf(dirname, "AUCTIONS/%03d/BIDS", aid);
    entries = scandir(dirname, &filelist, 0, alphasort);
    if (entries <= 0) {
        // Could test for -1 since entries count always includes '.' and '..'
        return 0;
    }
    n_bids = 0;
    while (entries--) {
        len = strlen(filelist[entries]->d_name);
        if (len == 10) {
            strcpy(fname, filelist[entries]->d_name);
            sprintf(pathname, "AUCTIONS/%03d/BIDS/%s", aid, fname);
            if (LoadBid(pathname, list)) ++n_bids;
        }
        free(filelist[entries]);
        if (n_bids == 50) {
            break;
        }
    }
    free(filelist);
    return n_bids;
}


int show_record(char* input, char* output){
    char file_path[45];
    int aid, n_bids;
    sscanf(input, "%d", &aid);       // NOT YET COMPLETED
    sprintf(file_path, "AUCTIONS/%03d", aid);
    DIR *dir = opendir(file_path);
    if (dir == NULL) {
        return 0; //not exist
    }
    char start_path[45], end_path[45], line[128];
    sprintf(start_path, "AUCTIONS/%03d/START_%03d.txt", aid, aid);
    FILE *startFile = fopen(start_path, "r");
    fgets(line, sizeof(line), startFile);
    fclose(startFile);
    strcpy(output, line);

    BIDLIST *list = (BIDLIST*)malloc(sizeof(BIDLIST));
    int total_bids = GetBidList(aid, list);
    char bid_info[128];    
    for(n_bids=0; n_bids < total_bids; n_bids++){
        sprintf(bid_info, " B %s %06d %s %ld", list->uid[n_bids], list->value[n_bids], list->bid_datetime[n_bids], list->bid_sec_time[n_bids]);
        strcat(output, bid_info);
    }
    
    sprintf(end_path, "AUCTIONS/%03d/END_%03d.txt", aid, aid);
    FILE *endFile = fopen(end_path, "r");
    if(endFile != NULL){
        fgets(line, sizeof(line), endFile);
        fclose(endFile);
        strcat(output, " E ");
        strcat(output, line);
    }
    free(list);
    return 1;
}

char* show_asset(char* input) {
    int aid;
    char *ret;
    sscanf(input, "%d", &aid);

    char asset_fname[128], name[12], path[50];
    float start_value;
    int timeactive; 
    
    sprintf(path, "AUCTIONS/%03d/START_%03d.txt", aid, aid);
    FILE* tf = fopen(path, "rb");
    if (tf == NULL) {
        perror("Error opening file (reading)");
        ret = malloc(9);
        strcpy(ret, "RSA NOK\n");
        return ret;
    }
    fscanf(tf, "%*s %s %s %*f %*d %*s", name, asset_fname);
    fclose(tf);

    long Fsize = calculateFileSize(asset_fname); // Calculate file size
    char *Fdata;
    if(!readFileContents(asset_fname, &Fdata, Fsize)) {
        perror("Failed to read file"); 
        ret = malloc(9);
        strcpy(ret, "RSA NOK\n");
        return ret;
        }

    const char *Fname = strrchr(asset_fname, '/') ? strrchr(asset_fname, '/') + 1 : asset_fname; // Extract file name
    long totalSize = snprintf(NULL, 0, "RSA OK %s %ld ", Fname, Fsize);
    char *aux = malloc(totalSize + Fsize + 2); // +1 for the null terminator
    sprintf(aux, "RSA OK %s %ld ", Fname, Fsize);
    memcpy(aux + totalSize, Fdata, Fsize);
    aux[totalSize + Fsize] = '\n';
    aux[totalSize + Fsize + 1] = '\0';
    free(Fdata);

    ret = malloc(totalSize+Fsize+2);
    ret = aux;
    return ret;
}

/*----------------------------------------------------------------------------*/
long TCP_sread(int fd, char** buffer) {
    int n;
    long bytesRead = 0;
    char *message = (char *)malloc(BUFFER_INCREMENT);

    if (message == NULL) {
        perror("Failed to allocate memory for buffer");
        return -1;
    }

    do {
        n = read(fd, message + bytesRead, BUFFER_INCREMENT);
        bytesRead += n;

        if (n == -1) {
            perror("Error reading from socket");
            free(message);
            return -1;
        } else if (n == 0) {
            break;
        }
        char *temp = realloc(message, bytesRead + BUFFER_INCREMENT);
        if (temp == NULL) {
            perror("Error reallocating memory");
            free(message);
            return -1;
        }
        message = temp;
    } while (1);
    *buffer = message;  // Assign the final result to the pointer passed as an argument
    printf("bytesRead: %ld\n", bytesRead);
    return bytesRead;
}


long TCP_swrite(int fd,char** buffer, long size) {
    int n;
    long bytesWritten = 0;
    long sizeWrite;

    do{ 
        if(bytesWritten+1024 > size){
            sizeWrite = size-bytesWritten;
        } else{
            sizeWrite = 1024;
        }
        n = write(fd, *buffer + bytesWritten, sizeWrite);
        if (n==-1) {perror("Error while writing to buffer"); return -1;}
        bytesWritten += n;

    } while(bytesWritten < size);
    return bytesWritten;
}
/*----------------------------------------------------------------------------*/
/*                                    TCP                                     */
/*----------------------------------------------------------------------------*/
void TCPserver(){
    int fd, newfd, errcode;
    ssize_t n;
    socklen_t addrlen;
    struct addrinfo hints, *res;
    struct sockaddr_in addr;
    char command[128];
 
    fd = socket(AF_INET, SOCK_STREAM, 0);     // TCP Socket
    if(fd== -1) /*error*/ exit(1); 

    memset(&hints, 0, sizeof hints);
    hints.ai_family=AF_INET;                // IPv4
    hints.ai_socktype=SOCK_STREAM;          // TCP socket
    hints.ai_flags=AI_PASSIVE;

    errcode=getaddrinfo(NULL, PORT, &hints, &res);
    if(errcode!=0)
    {
        perror("failed to find address");
        exit(1);
    }

    n=bind(fd, res->ai_addr, res->ai_addrlen);
    if(n==-1)
    {
        fprintf(stderr,"[-] Failed to Bind (TCP).");
        exit(1);
    }

    if(listen(fd, 5)==-1)
    {
        perror("[-] Failed to Listen");
        exit(1);
    }


    while(1)
    {
        addrlen=sizeof(addr);
        newfd = accept(fd, (struct sockaddr*)&addr, &addrlen);
        if(newfd == -1) 
        {
            perror("failed to accept connection");
            exit(1);
        }

         // Allocate memory for the buffer dynamically
        
        char *buffer;
        n=TCP_sread(newfd, &buffer);
        if(n==-1){write(1, "Error while TCP reading.\n", 25);
        freeaddrinfo(res);}

        if (sscanf(buffer, "%s", command) != 1) {
            fprintf(stderr, "[-] Error extracting the first word.\n");
            freeaddrinfo(res);
            close(fd);
            break;
        }
        
        printf("n: %ld\n", n);

        char *args = malloc(n-4); // 4 char = "CMD " 
        memcpy(args, buffer+4, n-4);

        free(buffer);
        buffer = (char*)malloc(10); //"CMD STA\n" = 8 chars maximum

        if(strcmp(command, "OPA") == 0){
            strcpy(buffer, "ROA ");
            switch(open_auction(args)){
                case 0:
                {strcat(buffer, "NOK"); break;}
                case 1:
                {strcat(buffer, "OK"); break;}
                case 2:
                {strcat(buffer, "REG"); break;}
            }
        }else if(strcmp(command, "CLS") == 0){
            printf("[+] From User: %s", buffer);
            strcpy(buffer, "RCL ");
            switch(close_auction(args)){
                case 0:
                {strcat(buffer, "END"); break;}
                case 1:
                {strcat(buffer, "OK"); break;}
                case 2:
                {strcat(buffer, "NLG"); break;}
                case 3:
                {strcat(buffer, "EAU"); break;}
                case 4:
                {strcat(buffer, "EOW"); break;}
            }
        }else if(strcmp(command, "SAS") == 0){
            printf("[+] From User: %s", buffer);
            buffer = show_asset(args);
        }else if(strcmp(command, "BID") == 0){
            printf("[+] From User: %s", buffer);
            strcpy(buffer, "RBD ");
            switch(bid_on_auction(args)){
                case 0:
                {strcat(buffer, "NOK"); break;}
                case 1:
                {strcat(buffer, "ACC"); break;}
                case 2:
                {strcat(buffer, "NLG"); break;}
                case 3:
                {strcat(buffer, "ILG"); break;}
                case 4:
                {strcat(buffer, "REF"); break;}
            }
        }else {
            freeaddrinfo(res);
            exit(1);}

        buffer[strlen(buffer)+1] = '\0';
        strcat(buffer, "\n");
        printf("%s\n", buffer);

        long buff_size = strlen(buffer)+1;
        n=TCP_swrite(newfd, &buffer, buff_size);
        if(n==-1) exit(1);

        free(buffer);
        free(args);
        close(newfd);
    }
    freeaddrinfo(res);
    close(fd);
}
/*----------------------------------------------------------------------------*/
/*                                    UDP                                     */
/*----------------------------------------------------------------------------*/
void UDPserver(){
   int fd, errcode;
    ssize_t n;
    socklen_t addrlen;
    struct addrinfo hints, *res;
    struct sockaddr_in addr;

    char buffer[512], command[128], args[128], output[512];

    printf("[+] Initializing...\n");

    fd = socket(AF_INET, SOCK_DGRAM, 0);     // UDP Socket
    if(fd== -1)
    {
        fprintf(stderr,"[-] Failed to create Socket.");
        exit(1);
    }
    memset(&hints, 0, sizeof hints);
    hints.ai_family=AF_INET;
    hints.ai_socktype=SOCK_DGRAM;

    errcode=getaddrinfo(NULL, PORT, &hints, &res);
    if(errcode!=0)
    {
        fprintf(stderr,"[-] Failed to get Address info.");
        exit(1);
    }
    n=bind(fd, res->ai_addr, res->ai_addrlen);
    if(n==-1)
    {
        fprintf(stderr,"[-] Failed to Bind.");
        freeaddrinfo(res);
        exit(1);
    }

    printf("[+] Bind to port %s\n", PORT);
    printf("[+] Waiting for communication...\n");

    while(1)
    {
        addrlen=sizeof(addr);
        n=recvfrom(fd, buffer, 128, 0, (struct sockaddr*) &addr, &addrlen);
        if(n==-1)
        {
            fprintf(stderr,"[-] Failed to receive.");    
            exit(1);
        }

        write(1, "[+] From User: ", 15); write(1, buffer, n);
        
        if (sscanf(buffer, "%s", command) != 1) {
            fprintf(stderr, "[-] Error extracting the first word.\n");
            break;
        }


        remove_command(buffer, command);    // Removes "XXX" from buffer
        strcpy(args, buffer);               // Copies from buffer to args

//CHECK
        if(strcmp(command, "LIN") == 0){
            strcpy(buffer, "RLI ");
            switch(login(args)){
                case 0:
                {strcat(buffer, "NOK"); break;}
                case 1:
                {strcat(buffer, "OK"); break;}
                case 2:
                {strcat(buffer, "REG"); break;}
            }
        }

//CHECK
        else if(strcmp(command, "LOU") == 0){
            strcpy(buffer, "RLO ");
            switch(logout(args)){
                case 0:
                {strcat(buffer, "NOK"); break;}
                case 1:
                {strcat(buffer, "OK"); break;}
                case 2:
                {strcat(buffer, "UNR"); break;}
            }
        }

        else if(strcmp(command, "UNR") == 0){
            strcpy(buffer, "RUR ");
            switch(unregister(args)){
                case 0:
                {strcat(buffer, "NOK"); break;}
                case 1:
                {strcat(buffer, "OK"); break;}
                case 2:
                {strcat(buffer, "UNR"); break;}
            }
        }

        else if(strcmp(command, "LMA") == 0){
            strcpy(buffer, "RMA ");
            switch(auctions_n_bids(args, output, "LMA")){
                case 0:
                {strcat(buffer, "NOK"); break;}
                case 1:
                {strcat(buffer, "OK");
                strcat(buffer, output);
                break;}
                case 2:
                {strcat(buffer, "NLG"); break;}
            }
        }

        else if(strcmp(command, "LMB") == 0){
            strcpy(buffer, "RMB ");
            switch(auctions_n_bids(args, output, "LMB")){
                case 0:
                {strcat(buffer, "NOK"); break;}
                case 1:
                {strcat(buffer, "OK");
                strcat(buffer, output);
                break;}
                case 2:
                {strcat(buffer, "NLG"); break;}
            }
        }

        else if(strcmp(command, "LST") == 0){
            strcpy(buffer, "RLS ");
            switch(auctions_n_bids(args, output, "LST")){
                case 0:
                {strcat(buffer, "NOK"); break;}
                case 1:
                {strcat(buffer, "OK");
                strcat(buffer, output);
                break;}
                case 2:
                {strcat(buffer, "NLG"); break;}
            }
        }

        else if(strcmp(command, "SRC") == 0){
            strcpy(buffer, "RRC ");
            switch(show_record(args, output)){
                case 0:
                {strcat(buffer, "NOK"); break;}
                case 1:
                {strcat(buffer, "OK");
                strcat(buffer, output);
                break;}
            }   
        }else exit(1);


        buffer[strlen(buffer)+1] = '\0';
        strcat(buffer, "\n");

        write(1, "[+] Message sent: ", 18); write(1, buffer, strlen(buffer));
        n=sendto(fd, buffer, strlen(buffer), 0, (struct sockaddr*) &addr, addrlen);
        if(n==-1)
        {
            fprintf(stderr,"Failed to send to.");
            exit(1);
        }
    }
    freeaddrinfo(res);
    close(fd);
}


int main(void)
{
    if (ASport==NULL) ASport = PORT;
    dir_init();
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    } else if (pid > 0) {
        TCPserver();
    } else {
        UDPserver();
    }
} 