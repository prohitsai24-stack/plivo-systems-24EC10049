/* BASELINE SENDER (C) — naive on purpose. Rewrite it (C, C++, Go, or Rust).
 *
 * Ports (all 127.0.0.1):
 *   bind 47010  <- harness source delivers frame i here at t0 + i*20ms
 *                  (format: 4-byte big-endian seq + 160-byte payload)
 *   send 47001  -> relay uplink toward the receiver (YOUR wire format)
 *   bind 47004  <- feedback from your receiver, via the relay (optional)
 *
 * This baseline forwards each frame once, unchanged, and ignores feedback.
 * No redundancy, no retransmission. It cannot pass. That is the point.
 *
 * Env vars available if you want them: T0 (epoch seconds, float),
 * DURATION_S, DELAY_MS. The harness kills this process when the run ends,
 * so a forever-loop is fine.
 *
 * build: make        run: python3 run.py --delay_ms 60
 */
#include <arpa/inet.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define PAYLOAD_SIZE 160
#define DATA_PACKET_SIZE 165

int main(void) {
    int in_fd = socket(AF_INET, SOCK_DGRAM, 0);

    struct sockaddr_in in_addr = {0};
    in_addr.sin_family = AF_INET;
    in_addr.sin_port = htons(47010);
    in_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (bind(in_fd, (struct sockaddr *)&in_addr, sizeof(in_addr)) < 0) {
        perror("bind 47010");
        return 1;
    }

    int out_fd = socket(AF_INET, SOCK_DGRAM, 0);

    struct sockaddr_in relay = {0};
    relay.sin_family = AF_INET;
    relay.sin_port = htons(47001);
    relay.sin_addr.s_addr = inet_addr("127.0.0.1");

    unsigned char input[164];
    unsigned char packet[DATA_PACKET_SIZE];

    unsigned char previous_payload[PAYLOAD_SIZE];
    uint32_t previous_seq = 0;
    int have_previous = 0;

    for (;;) {
        ssize_t n = recvfrom(in_fd, input, sizeof(input), 0, NULL, NULL);

        if (n != 164) {
            continue;
        }

        uint32_t seq_network;
        memcpy(&seq_network, input, 4);
        uint32_t seq = ntohl(seq_network);

        /* Type 0: normal data packet */
        packet[0] = 0;
        memcpy(packet + 1, input, 164);

        sendto(out_fd, packet, sizeof(packet), 0,
               (struct sockaddr *)&relay, sizeof(relay));

        /*
         * After receiving the second frame of each pair,
         * send XOR parity for the two frames.
         */
        if (have_previous && seq == previous_seq + 1) {
            packet[0] = 1;

            uint32_t base_network = htonl(previous_seq);
            memcpy(packet + 1, &base_network, 4);

            for (int i = 0; i < PAYLOAD_SIZE; i++) {
                packet[5 + i] =
                    previous_payload[i] ^ input[4 + i];
            }

            sendto(out_fd, packet, sizeof(packet), 0,
                   (struct sockaddr *)&relay, sizeof(relay));

            have_previous = 0;
        } else {
            previous_seq = seq;
            memcpy(previous_payload, input + 4, PAYLOAD_SIZE);
            have_previous = 1;
        }
    }

    return 0;
}