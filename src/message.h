#ifndef MESSAGE_H
#define MESSAGE_H

#include "protocol.h"

// ============================================================================
// Message Parsing/Building
// ============================================================================

/**
 * Parse a Read Request (RRQ) packet
 *
 * @param buffer      The received packet buffer
 * @param len         Length of received data
 * @param window_size Output: extracted window size (1-9)
 * @param filename    Output buffer: extracted filename (caller must allocate)
 * @param filename_max_len Maximum length of filename buffer
 * @return 0 on success, -1 on parse error
 */
int parse_rrq(const char *buffer, size_t len, char *window_size, char *filename,
              size_t filename_max_len);

/**
 * Parse an ACK packet
 *
 * @param buffer  The received packet buffer
 * @param len     Length of received data
 * @param seq_no  Output: extracted sequence number
 * @return 0 on success, -1 on parse error
 */
int parse_ack(const char *buffer, size_t len, char *seq_no);

#endif /* MESSAGE_H */
