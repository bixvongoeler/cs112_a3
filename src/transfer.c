#include "transfer.h"

// bufsize 1024
#define ACK_BUFSIZE 10

typedef struct {
        char type;
        char packet_num;
        char data[512];
        size_t data_len;
} data_packet_t;

// Window state
typedef struct {
        int base; // First unacked packet
        int next_seq_num; // Next packet to send
        int window_size; // Max window size
        int timeout_count; // Consecutive timeouts
        data_packet_t packets[51]; // Array of packets (max 51)
        int total_packets; // Total number of packets
} window_state_t;

int handle_file_transfer(int sockfd, struct sockaddr_in *client_addr,
                         socklen_t client_len, const char *rrq_buffer,
                         size_t rrq_len)
{
        assert(sockfd >= 0);
        assert(client_addr != NULL);
        assert(client_len > 0);
        assert(rrq_buffer != NULL);
        assert(rrq_len > 0);

        /* Parse RRQ Message */
        char filename[20] = { 0 };
        char windowsize;
        int status =
                parse_rrq(rrq_buffer, rrq_len, &windowsize, filename, FILENAME_MAX);
        if (status != 0) {
                return status;
        }

        // Open the file
        int new_fd = open(filename, O_RDONLY);
        if (new_fd == -1) {
                char err_packet[1] = { MSG_ERROR };
                sendto(sockfd, err_packet, ERR_PACKET_LEN, 0,
                       (struct sockaddr *)client_addr, client_len);
                return -1;
        }

        send_file_gbn(sockfd, client_addr, client_len, new_fd, windowsize);

        return 0;
}

void build_window_state(window_state_t *state, int file_fd, char window_size)
{
        assert(state != NULL);
        state->base = 0;
        state->next_seq_num = 0;
        state->window_size = (int)window_size;
        state->timeout_count = 0;
        state->total_packets = 0;

        char filebuffer[MAX_DATA_LEN];
        ssize_t bytes_read = 512;
        while (bytes_read == MAX_DATA_LEN) {
                bytes_read = read(file_fd, filebuffer, MAX_DATA_LEN);
                if (bytes_read == -1) {
                        perror("Error reading from file");
                        assert(0);
                }
                /* Check if we've exceeded max sequence number */
                if (state->total_packets > MAX_SEQ_NUM) {
                        perror("File too large (exceeds max sequence number)");
                        close(file_fd);
                        assert(0);
                }

                data_packet_t *curr = &state->packets[state->total_packets];
                curr->type = MSG_DATA;
                curr->packet_num = state->total_packets;
                memcpy(curr->data, filebuffer, bytes_read);
                curr->data_len = bytes_read;
                state->total_packets++;
        }

        // Close input_file
        int status = close(file_fd);
        if (status == -1) {
                error("Error closing file");
        }
}

int send_file_gbn(int sockfd, struct sockaddr_in *client_addr, socklen_t client_len,
                  int file_fd, char window_size)
{
        window_state_t state;
        build_window_state(&state, file_fd, window_size);

        /* Track next sequence number to send */
        int next_seq_num = 0;

        /* Main Go-Back-N loop */
        while (state.base < state.total_packets) {
                /* Calculate window end */
                int window_end = state.base + state.window_size;
                if (window_end > state.total_packets) {
                        window_end = state.total_packets;
                }

                /* Send new packets (from next_seq_num up to window_end) */
                for (int i = next_seq_num; i < window_end; i++) {
                        data_packet_t *pkt = &state.packets[i];

                        /* Build packet buffer: type + seq_no + data */
                        char send_buf[514]; /* Max: 1 type + 1 seq + 512 data */
                        send_buf[0] = pkt->type;
                        send_buf[1] = pkt->packet_num;
                        memcpy(&send_buf[2], pkt->data, pkt->data_len);

                        size_t packet_len = 2 + pkt->data_len;

                        ssize_t n = sendto(sockfd, send_buf, packet_len, 0,
                                           (struct sockaddr *)client_addr,
                                           client_len);
                        printf("Sent packet %d in window [%d -> %d][nsn: %d]\n",
                               pkt->packet_num, state.base, window_end,
                               next_seq_num);

                        if (n < 0) {
                                perror("ERROR in sendto");
                                return -1;
                        }
                }
                /* Update next_seq_num to window_end */
                next_seq_num = window_end;

                /* Wait for ACK with 3 second timeout */
                char ack_buf[ACK_BUFSIZE] = { 0 };
                ssize_t ack_len = wait_for_ack(sockfd, 3, ack_buf, ACK_BUFSIZE);

                if (ack_len == 0) {
                        /* Timeout occurred */
                        state.timeout_count++;
                        printf("Timeout %d\n", state.timeout_count);
                        if (state.timeout_count >= 5) {
                                /* 5 consecutive timeouts, abort */
                                printf("Max Timeout Occurred, dropping\n");
                                return -1;
                        }
                        /* Reset next_seq_num to base for retransmission */
                        next_seq_num = state.base;
                        continue;
                } else if (ack_len < 0) {
                        /* Error receiving ACK */
                        return -1;
                } else {
                        /* ACK received, parse it */
                        char ack_seq_no;
                        if (parse_ack(ack_buf, ack_len, &ack_seq_no) != 0) {
                                /* Invalid ACK, ignore and wait for timeout */
                                continue;
                        }

                        /* Check if ACK is for a packet in our window */
                        if (ack_seq_no >= state.base && ack_seq_no < window_end) {
                                /* Move window forward to ack_seq_no + 1 */
                                int old_base = state.base;
                                state.base = ack_seq_no + 1;
                                printf("ACK received for packet %d\n", ack_seq_no);

                                /* Reset timeout count when window moves */
                                if (state.base > old_base) {
                                        state.timeout_count = 0;
                                }
                        } else {
                                printf("Out of window ACK received for packet %d\n",
                                       ack_seq_no);
                        }
                        /* If ACK is for old packet or duplicate, ignore it */
                }
        }

        return 0;
}

ssize_t wait_for_ack(int sockfd, int timeout_sec, char *ack_buffer,
                     size_t buffer_size)
{
        fd_set readfds;
        struct timeval timeout;

        /* Clear the file descriptor set */
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);

        /* Set timeout */
        timeout.tv_sec = timeout_sec;
        timeout.tv_usec = 0;

        /* Wait for data to be available or timeout */
        int select_result = select(sockfd + 1, &readfds, NULL, NULL, &timeout);

        if (select_result < 0) {
                /* Error in select */
                perror("ERROR in select");
                return -1;
        } else if (select_result == 0) {
                /* Timeout occurred */
                return 0;
        } else {
                /* Data is available, receive it */
                ssize_t n = recvfrom(sockfd, ack_buffer, buffer_size, 0, NULL, NULL);
                if (n < 0) {
                        perror("ERROR in recvfrom");
                        return -1;
                }
                return n;
        }
}
