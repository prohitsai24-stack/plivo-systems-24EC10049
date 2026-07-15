# Run Log

## Experiment 1
Profile: A  
delay_ms: 40  
Miss rate: 6.27%  
Bandwidth overhead: 1.02x  
Result: INVALID  

Started with the baseline implementation. Each frame was transmitted only once, so dropped packets could not be recovered.

## Experiment 2
Profile: A  
delay_ms: 100  
Miss rate: 0.20%  
Bandwidth overhead: 1.55x  
Result: VALID  

Added XOR-based redundancy for pairs of consecutive frames. The receiver can recover one missing frame from a pair using the received frame and the parity packet.

## Experiment 3
Profile: A  
delay_ms: 80  
Miss rate: 0.20%  
Bandwidth overhead: 1.55x  
Result: VALID  

Reduced the playout delay while keeping the same recovery mechanism.

## Experiment 4
Profile: A  
delay_ms: 60  
Miss rate: 0.27%  
Bandwidth overhead: 1.55x  
Result: VALID  

Further reduced the delay. The result remained valid.

## Experiment 5
Profile: A  
delay_ms: 40  
Miss rate: 3.47%  
Bandwidth overhead: 1.55x  
Result: INVALID  

At 40 ms, many recovery packets could not arrive before the frame deadlines.

## Experiment 6
Profile: B  
delay_ms: 60  
Miss rate: 26.07%  
Bandwidth overhead: 1.55x  
Result: INVALID  

Profile B had harsher network conditions, so 60 ms was not sufficient.

## Experiment 7
Profile: B  
delay_ms: 120  
Miss rate: 0.80%  
Bandwidth overhead: 1.55x  
Result: VALID  

Increasing the playout delay provided enough time for most original or recovery packets to arrive.

## Experiment 8
Profile: B  
delay_ms: 100  
Miss rate: 0.80%  
Bandwidth overhead: 1.55x  
Result: VALID  

Reduced the delay to 100 ms while remaining within the 1% miss-rate limit.

## Experiment 9
Profile: B  
delay_ms: 80  
Miss rate: 2.67%  
Bandwidth overhead: 1.55x  
Result: INVALID  

The lower delay caused too many deadline misses.

## Experiment 10
Profile: B  
delay_ms: 90  
Miss rate: 1.27%  
Bandwidth overhead: 1.55x  
Result: INVALID  

The miss rate was still above the required 1% limit.

## Experiment 11
Profile: B  
delay_ms: 95  
Miss rate: 1.07%  
Bandwidth overhead: 1.55x  
Result: INVALID  

This was close to the validity threshold but still exceeded the 1% miss-rate limit.

## Final Choice

Selected delay_ms: 100

This was the lowest tested delay that remained valid on both practice profiles.