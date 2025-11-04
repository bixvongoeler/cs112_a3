#include "message.h"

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
              size_t filename_max_len)
{
        /* Check packet greatere than min size */
        if (len < 3) {
                printf("Invalid RRQ: Packet too Short\n");
                return -1;
        }

        /* Check message type */
        if (buffer[0] != MSG_RRQ) {
                printf("Invalid RRQ: Bad MSG Type\n");
                return -1;
        }

        /* Extract window size */
        *window_size = buffer[1];

        /* Check window size is valid (1-9) */
        if (*window_size < 1 || *window_size > 9) {
                printf("Invalid RRQ: Window outside expected range (1-9)\n");
                return -1;
        }

        /* Extract filename - starts at buffer[2] */
        size_t i;
        for (i = 0; i < len - 2 && i < filename_max_len - 1; i++) {
                filename[i] = buffer[2 + i];
                if (buffer[2 + i] == '\0') {
                        break;
                }
        }

        /* Ensure null termination */
        if (i == filename_max_len - 1) {
                filename[i] = '\0';
        }

        /* Check that we found a null terminator */
        if (i == len - 2 && buffer[2 + i - 1] != '\0') {
                printf("Invalid RRQ: Filename not NULL terminated\n");
                return -1;
        }

        return 0;
}

/**
 * Parse an ACK packet
 *
 * @param buffer  The received packet buffer
 * @param len     Length of received data
 * @param seq_no  Output: extracted sequence number
 * @return 0 on success, -1 on parse error
 */
int parse_ack(const char *buffer, size_t len, char *seq_no)
{
        /* Check packet size: type (1) + seq_no (1) = 2 bytes */
        if (len < 2) {
                printf("Invalid ACK: Packet too Short\n");
                return -1;
        }

        /* Check message type */
        if (buffer[0] != MSG_ACK) {
                printf("Invalid ACK: Bad message type\n");
                return -1;
        }

        /* Extract sequence number */
        *seq_no = buffer[1];

        /* Validate sequence number range (0-50) */
        if (*seq_no < 0 || *seq_no > MAX_SEQ_NUM) {
                printf("Invalid ACK: Sequence Num Out of Expected Range (0-50)\n");
                return -1;
        }

        return 0;
}
