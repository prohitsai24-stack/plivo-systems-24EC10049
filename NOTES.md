# Notes

The sender groups consecutive frames into pairs and sends each original frame normally.  
For every pair, it also sends an XOR parity packet containing the XOR of the two 160-byte payloads.  
The receiver stores received frames and parity packets.  
If exactly one frame from a pair is missing, the receiver reconstructs it using the other frame and the XOR parity.  
Duplicate packets are ignored using the stored-frame state.  
This approach uses approximately 1.55x bandwidth, remaining below the 2.0x limit.  
The selected grading playout delay is 100 ms.  
The design performs well when at most one packet in a protected pair is lost.  
It cannot recover a pair when both original frames are lost or when the required recovery data arrives after the deadline.  
Bursty losses and large jitter spikes are therefore the main limitations.