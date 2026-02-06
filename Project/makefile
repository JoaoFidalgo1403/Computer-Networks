CC = gcc
CFLAGS = 
SRC_DIR = .
OUT_DIR = .

all: as user

as: $(SRC_DIR)/as.c $(SRC_DIR)/connections.c $(SRC_DIR)/directories.c
	$(CC) $(CFLAGS) $^ -o $(OUT_DIR)/as

user: $(SRC_DIR)/user.c $(SRC_DIR)/connections.c $(SRC_DIR)/directories.c
	$(CC) $(CFLAGS) $^ -o $(OUT_DIR)/user

clean:
	rm -f $(OUT_DIR)/as $(OUT_DIR)/user
