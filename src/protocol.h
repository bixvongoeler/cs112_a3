#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <limits.h>
#include <assert.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/stat.h>

/*
 * error - wrapper for perror
 */
void error(char *msg);

// #define error(MSG)   \
//         perror(MSG); \
//         exit(1);

/* MESSAGE TYPES */
#define MSG_RRQ 1
#define MSG_DATA 2
#define MSG_ACK 3
#define MSG_ERROR 4
#define ERR_PACKET_LEN 1

/* Size & Length Constants */
#define MAX_SEQ_NUM 50
#define MAX_FILENAME_LEN 20
#define MAX_DATA_LEN 512

#define MAX_FILE_SIZE (MAX_DATA_LEN * MAX_SEQ_NUM)

#define BUFSIZE 1024

#endif
