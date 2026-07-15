/* BASELINE RECEIVER (C) — naive on purpose. Rewrite it (C, C++, Go, or Rust).
 *
 * Ports (all 127.0.0.1):
 *   bind 47002  <- media from your sender, via the hostile relay
 *   send 47020  -> harness player. MUST be: 4-byte big-endian seq +
 *                  160-byte payload. Frame i counts only if it arrives
 *                  BEFORE its deadline t0 + DELAY_MS + i*20ms.
 *   send 47003  -> feedback to your sender, via the relay (optional)
 *
 * This baseline forwards whatever arrives straight to the player: lost
 * frames stay lost, late frames stay late, duplicates are re-sent
 * harmlessly. All yours to fix — jitter buffer, reordering, recovery.
 *
 * Env vars available: T0, DURATION_S, DELAY_MS. Harness kills the process
 * at run end; a forever-loop is fine.
 */
#include <arpa/inet.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define PAYLOAD_SIZE 160
#define PACKET_SIZE 165
#define BUFFER_SIZE 10000

typedef struct {
    int present;
    unsigned char payload[PAYLOAD_SIZE];
} Frame;

typedef struct {
    int present;
    unsigned char payload[PAYLOAD_SIZE];
} Parity;

int main(void) {
    int in_fd = socket(AF_INET, SOCK_DGRAM, 0);

    struct sockaddr_in in_addr = {0};
    in_addr.sin_family = AF_INET;
    in_addr.sin_port = htons(47002);
    in_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (bind(in_fd, (struct sockaddr *)&in_addr, sizeof(in_addr)) < 0) {
        perror("bind 47002");
        return 1;
    }

    int out_fd = socket(AF_INET, SOCK_DGRAM, 0);

    struct sockaddr_in player = {0};
    player.sin_family = AF_INET;
    player.sin_port = htons(47020);
    player.sin_addr.s_addr = inet_addr("127.0.0.1");

    static Frame frames[BUFFER_SIZE];
    static Parity parity_packets[BUFFER_SIZE / 2];

    unsigned char packet[2048];
    unsigned char output[164];

    for (;;) {
        ssize_t n = recvfrom(in_fd, packet, sizeof(packet), 0, NULL, NULL);

        if (n != PACKET_SIZE) {
            continue;
        }

        unsigned char type = packet[0];

        uint32_t seq_network;
        memcpy(&seq_network, packet + 1, 4);
        uint32_t seq = ntohl(seq_network);

        if (seq >= BUFFER_SIZE) {
            continue;
        }

        if (type == 0) {
            if (!frames[seq].present) {
                memcpy(frames[seq].payload, packet + 5, PAYLOAD_SIZE);
                frames[seq].present = 1;

                memcpy(output, packet + 1, 164);

                sendto(out_fd, output, sizeof(output), 0,
                       (struct sockaddr *)&player, sizeof(player));
            }

            uint32_t base = seq - (seq % 2);

            if (base + 1 < BUFFER_SIZE &&
                parity_packets[base / 2].present) {

                uint32_t other = (seq == base) ? base + 1 : base;

                if (!frames[other].present) {
                    for (int i = 0; i < PAYLOAD_SIZE; i++) {
                        frames[other].payload[i] =
                            parity_packets[base / 2].payload[i] ^
                            frames[seq].payload[i];
                    }

                    frames[other].present = 1;

                    uint32_t other_network = htonl(other);
                    memcpy(output, &other_network, 4);
                    memcpy(output + 4, frames[other].payload, PAYLOAD_SIZE);

                    sendto(out_fd, output, sizeof(output), 0,
                           (struct sockaddr *)&player, sizeof(player));
                }
            }
        } else if (type == 1) {
            uint32_t base = seq;

            if (base + 1 >= BUFFER_SIZE) {
                continue;
            }

            memcpy(parity_packets[base / 2].payload,
                   packet + 5,
                   PAYLOAD_SIZE);

            parity_packets[base / 2].present = 1;

            int first_present = frames[base].present;
            int second_present = frames[base + 1].present;

            if (first_present ^ second_present) {
                uint32_t known = first_present ? base : base + 1;
                uint32_t missing = first_present ? base + 1 : base;

                for (int i = 0; i < PAYLOAD_SIZE; i++) {
                    frames[missing].payload[i] =
                        parity_packets[base / 2].payload[i] ^
                        frames[known].payload[i];
                }

                frames[missing].present = 1;

                uint32_t missing_network = htonl(missing);
                memcpy(output, &missing_network, 4);
                memcpy(output + 4, frames[missing].payload, PAYLOAD_SIZE);

                sendto(out_fd, output, sizeof(output), 0,
                       (struct sockaddr *)&player, sizeof(player));
            }
        }
    }

    return 0;
}