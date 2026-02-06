/*
 *  User
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "connections.h"


#define USER_ID_SIZE 6
#define PASSWORD_SIZE 8


char *ASIP;
char *ASport = NULL;
int term_has_login = 0;

struct LoggedInUser{
    char uid[USER_ID_SIZE+2];
    char pass[PASSWORD_SIZE+2];
};

struct LoggedInUser userInfo;
 


/*-------------------------------INITIAL PARSE--------------------------------*/
void parse_arguments(int argc, char *argv[]) {

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-n") == 0) {
            if (i + 1 < argc) {
                ASIP = argv[i + 1];
                i++; // Skip the next argument
            } else {
                fprintf(stderr, "Error: Missing value for ASIP\n");
                exit(EXIT_FAILURE);
            }
        } else if (strcmp(argv[i], "-p") == 0) {
            if (i + 1 < argc) {
                ASport = argv[i + 1];
                i++; // Skip the next argument
            } else {
                fprintf(stderr, "Error: Missing value for ASport\n");
                exit(EXIT_FAILURE);
            }
        } 
        else {
            fprintf(stderr, "Error: Unknown option %s\n", argv[i]);
            exit(EXIT_FAILURE);
        }
    }
}
/*---------------------------READ IMAGES--------------------------------------*/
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
void readFileContents(const char *filename, char **buffer, long fileSize) {
    FILE *file = fopen(filename, "rb");
    if (file == NULL) {
        perror("Error opening file (reading)");
        exit(EXIT_FAILURE);
    }

    *buffer = malloc(fileSize);
    if (*buffer == NULL) {
        perror("Error allocating memory");
        exit(EXIT_FAILURE);
    }

    fread(*buffer, 1, fileSize, file);
    fclose(file);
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

void clearUserInfo() {
    // Set the uid and pass to empty strings
    term_has_login = 0;
    userInfo.uid[0] = '\0';
    userInfo.pass[0] = '\0';

}

void printUserInfo() {
    printf("userInfo.uid: %s\tuserInfo.pass: %s\n", userInfo.uid, userInfo.pass);
}


char* simple_server_command(char *input, const char *command, const char *as_command) {
    char* res = (char*)malloc(128);

    if(strcmp(as_command, "LOU") == 0 || strcmp(as_command, "UNR") == 0){sprintf(res, "%s %s %s\n", as_command, userInfo.uid, userInfo.pass);}
    
    else if(strcmp(as_command, "LMA") == 0 || strcmp(as_command, "LMB") == 0){sprintf(res, "%s %s\n", as_command, userInfo.uid);}

    else if(strcmp(as_command, "CLS") == 0 || strcmp(as_command, "BID") == 0){remove_command(input, command); sprintf(res, "%s %s %s%s", as_command, userInfo.uid, userInfo.pass, input);}
    
    else{remove_command(input, command); sprintf(res, "%s%s", as_command, input);} //Input already contains the space in between

    return res;
}

int show_asset_client(char* input) {
    // input = "Fname Fsize Fdata"
    long Fsize;
    char Fname[26], fileSizeChar[8];

    sscanf(input, "%s %ld ", Fname, &Fsize);
    sprintf(fileSizeChar, "%ld", Fsize);
    const char *FdataStart = strstr(input, fileSizeChar) + strlen(fileSizeChar) + 1;

    FILE *imageFile = fopen(Fname, "wb");
    if (imageFile == NULL) {
        return 0;
    }

    fwrite(FdataStart, 1, Fsize+1, imageFile);
    fclose(imageFile);

    return 1;
}

/*----------------------------------------------------------------------------------*/

int main(int argc, char *argv[]) {
    parse_arguments(argc, argv);
    char input[128], command[128]; 
    char* as_command;

    while (1) {
        printf(">>> ");
        
        if (fgets(input, sizeof(input), stdin) == NULL) {
            fprintf(stderr, "Error reading input.\n");
            break;
        }

        // Use sscanf to extract the first word
        if (sscanf(input, "%s", command) != 1) {
            fprintf(stderr, "[-] Error extracting the first word.\n");
            break;
        }

        if(strcmp(input, "exit\n") == 0){    
            if(strlen(userInfo.uid)<1)
                return 0;
            else
                printf("\033[1;31mLogout first in order to exit!\033[0m\n");
        }

        // UDP connections

        else if(strcmp(command, "login") == 0){
            if (term_has_login == 1){printf("An account is already logged in.\n"); continue;}
            as_command = simple_server_command(input, command, "LIN");
            UDPclient(as_command, ASport, ASIP);
            if(strcmp(buffer, "RLI OK\n\n") == 0){
                remove_command(input, "LIN "); //No initial space on arguments
                input[strlen(input)-1] = '\0';
                sscanf(input, "%s %s", userInfo.uid, userInfo.pass);
                term_has_login = 1;
                printf("You have been successfully logged in.\n");
            
            } else if(strcmp(buffer, "RLI REG\n") == 0){
                remove_command(input, "LIN "); //No initial space on arguments
                input[strlen(input)-1] = '\0';
                sscanf(input, "%s %s", userInfo.uid, userInfo.pass);
                term_has_login = 1;
                printf("You have been successfully registered.\n");
            
            } else if(strcmp(buffer, "RLI NOK\n") == 0) printf("Invalid login.\n");
            
            free(as_command);


        }

        else if(strcmp(command, "logout") == 0){
            if(term_has_login = 0){printf("You're not logged in."); continue;}
            as_command = simple_server_command(input, command, "LOU");
            UDPclient(as_command, ASport, ASIP);
            free(as_command);

            if(strcmp(buffer, "RLO OK\n\n") == 0){      // Why does it need "\n\n"? Who knows
                clearUserInfo();
                term_has_login = 0;
                printf("You have successfully logged out.\n");
            }

            else if(strcmp(buffer, "RLO NOK\n\n") == 0) 
                printf("Something went wrong :/\n");

            
            else if(strcmp(buffer, "RLO UNR\n\n") == 0) 
                printf("Unknown User.\n");
        }

        else if(strcmp(command, "unregister") == 0){
            if(term_has_login = 0){printf("You're not logged in."); continue;}
            as_command = simple_server_command(input, command, "UNR");
            UDPclient(as_command, ASport, ASIP);
            free(as_command);


            if(strcmp(buffer, "RUR OK\n\n") == 0){
                clearUserInfo();
                printf("You have successfully unregistered your account.\n");
            } else if (strcmp(buffer, "RUR NOK\n") == 0) 
                printf("Account not logged in.\n");

            
            else if (strcmp(buffer, "RUR UNR\n") == 0) 
                printf("Unknown User.\n");

        }

        else if(strcmp(command, "myauctions") == 0 || strcmp(command, "ma") == 0){
            as_command = simple_server_command(input, command, "LMA");
            UDPclient(as_command, ASport, ASIP);
            free(as_command);          
            char status[8];
            strncpy(status, buffer, 7);
            status[7] = '\0';

            if(strcmp(status, "RMA OK ") == 0){
                remove_command(buffer,"RMA OK ");
                printf("%s\n", buffer);
            } else if (strcmp(status, "RMA NOK\n") == 0) 
                printf("You have no ongoing auctions.\n");
 
            else if (strcmp(status, "RMA NGL\n") == 0) 
                printf("You are not logged in.\n");
        }

        else if(strcmp(command, "mybids") == 0 || strcmp(command, "mb") == 0){
            as_command = simple_server_command(input, command, "LMB");
            UDPclient(as_command, ASport, ASIP);      
            free(as_command); 
            char status[8];
            strncpy(status, buffer, 7);
            status[7] = '\0';         

            if(strcmp(status, "RMB OK ") == 0){
                remove_command(buffer,"RMB OK ");
                printf("%s\n", buffer);
            } else if (strcmp(buffer, "RMB NOK\n") == 0) 
                printf("You have not made any bids.\n");

            else if (strcmp(buffer, "RMB NGL\n") == 0) 
                printf("You are not logged in.\n");
        }

        else if(strcmp(command, "list") == 0 || strcmp(command, "l") == 0){
            UDPclient("LST\n", ASport, ASIP);
            char status[8];
            strncpy(status, buffer, 7);
            status[7] = '\0';       

            if(strcmp(status, "RLS OK ") == 0){
                remove_command(buffer,"RLS OK ");
                printf("%s\n", buffer);
            } else if (strcmp(buffer, "RLS NOK\n") == 0) 
                printf("There are no ongoing auctions.\n");
        }

        else if(strcmp(command, "show_record") == 0 || strcmp(command, "sr") == 0){
            as_command = simple_server_command(input, command, "SRC");
            UDPclient(input, ASport, ASIP); 
            char status[8];
            strncpy(status, buffer, 7);
            status[7] = '\0'; 

            if(strcmp(status, "RRC OK ") == 0){
                remove_command(buffer,"RRC OK ");
                printf("%s\n", buffer);
            } else if (strcmp(buffer, "RRC NOK\n") == 0) 
                printf("Auction does not exist.\n");
        }

        // TCP connections 
        else if(strcmp(command, "open") == 0){
            char asset_fname[128], name[12];
            float start_value;
            int timeactive; 
            FILE* tf; 
            sscanf(input, "open %s %s %f %d", name, asset_fname, &start_value, &timeactive);
            long Fsize = calculateFileSize(asset_fname); // Calculate file size
            char *Fdata;
            readFileContents(asset_fname, &Fdata, Fsize); // Read file contents
            const char *Fname = strrchr(asset_fname, '/') ? strrchr(asset_fname, '/') + 1 : asset_fname; // Extract file name
            long totalSize = snprintf(NULL, 0, "OPA %s %s %s %.2f %d %s %ld ", userInfo.uid, userInfo.pass, name, start_value, timeactive, Fname, Fsize);
            char *aux = malloc(totalSize + Fsize + 2); // +1 for the null terminator
            sprintf(aux, "OPA %s %s %s %.2f %d %s %ld ", userInfo.uid, userInfo.pass, name, start_value, timeactive, Fname, Fsize);
            memcpy(aux + totalSize, Fdata, Fsize);
            aux[totalSize + Fsize] = '\n';
            aux[totalSize + Fsize + 1] = '\0';
            free(Fdata);
            TCPclient(aux, totalSize+Fsize+2, ASport, ASIP);
            free(as_command);

            if(strcmp(buffer, "ROA OK\n\n") == 0){
                clearUserInfo();
                printf("You have successfully opened an auction.\n");
            } else if (strcmp(buffer, "ROA NOK\n") == 0) 
                printf("Couldn't create auction.\n");

            
            else if (strcmp(buffer, "ROA UNR\n") == 0) 
                printf("User not registered.\n");

        }
        else if(strcmp(command, "close") == 0){
            as_command = simple_server_command(input, command, "CLS");

            printf("[+] Message sent: .%s.", as_command);

            TCPclient(as_command, strlen(as_command), ASport, ASIP);
            free(as_command);

            if(strcmp(buffer, "RCL OK\n\n") == 0)
                printf("You have successfully closed an auction.\n");
            else if (strcmp(buffer, "RCL NLG\n") == 0) 
                printf("User isn't logged in.\n");
            else if (strcmp(buffer, "RCL EAU\n") == 0) 
                printf("Auction not found.\n");
            else if (strcmp(buffer, "RCL EOW\n") == 0) 
                printf("Auction isn't from logged in user.\n");
            else if (strcmp(buffer, "RCL END\n") == 0) 
                printf("Auction already closed.\n"); 
        }
        else if(strcmp(command, "show_asset") == 0 || strcmp(command, "sa") == 0){
            as_command = simple_server_command(input, command, "SAS");

            printf("[+] Message sent: .%s.", as_command);

            TCPclient(as_command, strlen(as_command), ASport, ASIP);
            free(as_command);

            char cmd[5], status[5];

            sscanf(buffer, "%s %s ", cmd, status);
            if(strcmp(status, "OK")==0){
                remove_command(buffer, "RSA OK ");
                if(!show_asset_client(buffer))
                    printf("Unable to copy asset file.\n");
            }else {
                printf("Error getting asset file.\n");
            }
               
        }
        else if(strcmp(command, "bid") == 0 || strcmp(command, "b") == 0){
            as_command = simple_server_command(input, command, "BID");

            printf("[+] Message sent: .%s.", as_command);

            TCPclient(as_command, strlen(as_command), ASport, ASIP);

            if(strcmp(buffer, "RBD ACC\n") == 0)
                printf("Your bid was registered.\n");
            else if (strcmp(buffer, "RBD NLG\n") == 0) 
                printf("User isn't logged in.\n");
            else if (strcmp(buffer, "RBD NOK\n") == 0) 
                printf("Auction not active.\n");
            else if (strcmp(buffer, "RBD REF\n") == 0) 
                printf("Bid lower than highest bid of the auction.\n");
            else if (strcmp(buffer, "RBD ILG\n") == 0) 
                printf("Invalid bid. Can't bid on one's own auction.\n");  
        }
        else
        {
            fprintf(stderr, "\033[1;31m[-] Unknown command or incorrect structure.\033[0m\n");
        }
    }

    return 0;
}
