/*
 *  Functions for creating and deleting directories of Users/ Auctions
 */

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>
#include <dirent.h>
#include <string.h>

/*
typedef struct {
    // Structure for bid information
    // (Assuming there is a struct named BIDLIST in your code)
    // Add fields as needed for your application
} BIDLIST;

*/

/*-------------------------------------------------------------*/
int CreateAUCTIONDir(int AID) {
    char AID_dirname[15];
    char BIDS_dirname[20];
    int ret;

    if (AID < 1 || AID > 999)
        return 0;

    sprintf(AID_dirname, "AUCTIONS/%03d", AID);
    ret = mkdir(AID_dirname, 0700);
    if (ret == -1) /*something happens*/ return 0;

    sprintf(BIDS_dirname, "AUCTIONS/%03d/BIDS", AID);
    ret = mkdir(BIDS_dirname, 0700);

    if (ret == -1) {
        rmdir(AID_dirname);
        return 0;
    }

    return 1;
}


/*-------------------------------------------------------------*/
int CreateLogin(char *UID) {
    char login_name[35];
    FILE *fp;

    if (strlen(UID) != 6) /*something happens // Podemos por um função error_handler
     que recebe um numero de erro e resolve com um sitch cada caso*/ return 0;
    sprintf(login_name, "USERS/%s/%s_login.txt", UID, UID);
    fp = fopen(login_name, "w");
    if (fp == NULL) /*something happens*/ return 0;
    fprintf(fp, "Logged in\n");

    fclose(fp);
    return 1;
}

/*-------------------------------------------------------------*/
int EraseLogin(char *UID) {
    char login_name[35];

    if (strlen(UID) != 6) /*something happens*/ return 0;
    sprintf(login_name, "USERS/%s/%s_login.txt", UID, UID);

    if (unlink(login_name) != 0) /*something happens*/ return 0;
    return 1;
}

/*-------------------------------------------------------------*/
int CheckAssetFile(char *fname) {
    struct stat file_stat;
    int ret_stat;

    ret_stat = stat(fname, &file_stat);
    if (ret_stat == -1 || file_stat.st_size == 0) /*something happens*/ return 0;
    return file_stat.st_size;
}


/*-------------------------------------------------------------*/
//int LoadBid(const char *filename, BIDLIST *list);

/*-------------------------------------------------------------*/
/*

int GetBidList(int AID, BIDLIST *list) {
    struct dirent **file_list;
    int entries, n_bids, len;
    char dirname[20];
    char pathname[32];

    sprintf(dirname, "AUCTIONS/%03d/BIDS/", AID);
    entries = scandir(dirname, &file_list, 0, alphasort);
    if (entries <= 0) // Could test for -1 since entries count always includes "." and ".."
        /*something happens*/ 
        
    /*
        return 0;

    n_bids = 0;
    list->no_bids = 0;

    while (entries-- > 0) {
        len = strlen(file_list[entries]->d_name);

        if (len == 10) { // Discard '.', '..', and invalid file names by size
            sprintf(pathname, "AUCTIONS/%03d/BIDS/%s", AID, file_list[entries]->d_name);

            if (LoadBid(pathname, list))
                ++n_bids;
        }
        free(file_list[entries]);
        if (n_bids == 50) break;
    }
    free(file_list);
    return n_bids;
}

*/