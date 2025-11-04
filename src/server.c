#include "message.h"
#include "transfer.h"

int main(int argc, char **argv)
{
        /* check command line arguments */
        if (argc != 2) {
                write(STDERR_FILENO, "Usage: server <port>\n", 22);
                exit(1);
        }
        int portno = atoi(argv[1]);

        /* socket: create the parent socket */
        int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
        if (sockfd < 0)
                error("ERROR opening socket");

        int optval = 1;
        setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, (const void *)&optval,
                   sizeof(int));

        /* build the server's Internet address */
        struct sockaddr_in serveraddr; /* server's addr */
        bzero((char *)&serveraddr, sizeof(serveraddr));
        serveraddr.sin_family = AF_INET;
        serveraddr.sin_addr.s_addr = htonl(INADDR_ANY);
        serveraddr.sin_port = htons((unsigned short)portno);

        /* bind: associate the parent socket with a port */
        if (bind(sockfd, (struct sockaddr *)&serveraddr, sizeof(serveraddr)) < 0)
                error("ERROR on binding");

        /* main loop: wait for a datagram, then echo it */
        char buf[BUFSIZE]; /* message buf */
        struct sockaddr_in clientaddr; /* client addr */
        socklen_t clientlen = sizeof(clientaddr);
        while (1) {
                bzero(buf, BUFSIZE);
                /* receive a UDP datagram from a client */
                ssize_t n = recvfrom(sockfd, buf, BUFSIZE, 0,
                                     (struct sockaddr *)&clientaddr, &clientlen);
                if (n < 0) {
                        error("ERROR in recvfrom");
                }

                int status =
                        handle_file_transfer(sockfd, &clientaddr, clientlen, buf, n);
                if (status == -1) {
                        printf("Error occurred during file transfer. Waiting for next request\n");
                } else {
                        printf("File transfer completed. Waiting for next request.\n");
                }
        }
}
