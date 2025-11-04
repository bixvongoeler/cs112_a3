#ifndef TRANSFER_H
#define TRANSFER_H

#include "protocol.h"
#include "message.h"

// ============================================================================
// Go-Back-N Protocol Implementation
// ============================================================================
/**
 * Handle a complete file transfer request
 * Parses RRQ, opens the file, sends ERROR if needed, or initiates GBN transfer
 *
 * @param sockfd      UDP socket file descriptor
 * @param client_addr Client's address structure
 * @param client_len  Length of client address structure
 * @param rrq_buffer  The received RRQ packet
 * @param rrq_len     Length of RRQ packet
 * @return 0 on successful transfer, -1 on error
 */
int handle_file_transfer(int sockfd, struct sockaddr_in *client_addr,
                         socklen_t client_len, const char *rrq_buffer,
                         size_t rrq_len);

/**
 * Send a file using Go-Back-N protocol
 * Implements sliding window, timeout/retransmission logic
 *
 * @param sockfd      UDP socket file descriptor
 * @param client_addr Client's address structure
 * @param client_len  Length of client address structure
 * @param file_fd     Open file descriptor to read from
 * @param window_size Window size for Go-Back-N (1-9)
 * @return 0 on success, -1 on failure (e.g., 5 consecutive timeouts)
 */
int send_file_gbn(int sockfd, struct sockaddr_in *client_addr, socklen_t client_len,
                  int file_fd, char window_size);

/**
 * Send all packets in the current window
 *
 * @param sockfd       UDP socket file descriptor
 * @param client_addr  Client's address structure
 * @param client_len   Length of client address structure
 * @param packets      Array of packet buffers to send
 * @param packet_lens  Array of packet lengths
 * @param base         Starting sequence number (inclusive)
 * @param next_seq     Ending sequence number (exclusive)
 * @return 0 on success, -1 on send error
 */
int send_window(int sockfd, struct sockaddr_in *client_addr, socklen_t client_len,
                char packets[][514], size_t *packet_lens, int base, int next_seq);

/**
 * Wait for an ACK with timeout
 * Uses select() to implement timeout on recvfrom()
 *
 * @param sockfd      UDP socket file descriptor
 * @param timeout_sec Timeout in seconds
 * @param ack_buffer  Buffer to store received ACK packet
 * @param buffer_size Size of ack_buffer
 * @return Number of bytes received on success, 0 on timeout, -1 on error
 */
ssize_t wait_for_ack(int sockfd, int timeout_sec, char *ack_buffer,
                     size_t buffer_size);

#endif /* TRANSFER_H */
