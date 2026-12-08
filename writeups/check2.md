# Checkpoint 2 Writeup
My name: Tim
SUNet ID / lab attendance: Not applicable; independent study.
Time spent: Not measured; the study schedule is not an elapsed-time log.

## Structure and Design
Wrap32::wrap adds n to the zero point using the uint32_t addition helper.
unwrap obtains a modulo-2^32 offset by unsigned 32-bit subtraction.
It splits the checkpoint into a round number and a within-round offset,
then compares the current-round candidate with an adjacent candidate.
A guard prevents selecting a negative round when the checkpoint is small.
TCPReceiver adds only an optional ISN to the existing Reassembler.
receive records the first SYN's ISN and delegates data and FIN handling.
For non-SYN messages, ISN+1 is the data-index zero point; SYN uses ISN.
The unwrap checkpoint is bytes_pushed, in this shifted index space.
Reassembler handles clipping, duplicates, holes, and the stream endpoint.
ACK is absent before SYN; otherwise it wraps bytes_pushed + 1 + is_closed.
The window is available_capacity capped at UINT16_MAX; RST uses has_error.

## Alternative Design Choices
Explicitly comparing valid previous/current/next-round candidates would
make boundary checks more visible, at the cost of extra candidate logic.
I used distance-based branches instead; I did not benchmark alternatives.
Reusing stream state avoids caching ACK, capacity, or FIN completion.

## Implementation Challenges
I initially used the zero point as a divisor in wrap, rather than a bias.
I also confused UINT32_MAX with the round length, which is 2^32.
Selecting round - 1 at round zero caused unsigned underflow.
Receiver debugging exposed an empty optional dereference, a payload case
whose ACK did not advance, and a missing RST after a stream error.
AI supplied GDB backtrace and conditional-breakpoint commands for these.
Separating receipt of FIN from contiguous stream closure clarified ACKs.

## Validation and Remaining Issues
My recorded check2 run passed 30/30 tests, including receiver and speed
tests. ByteStream: 58.14/68.74/26.23 Gbit/s for pop sizes 4096/128/32.
Reassembler: 99.83 Gbit/s without overlap and 10.94 with 10x overlap.
After formatting, Codex reran check2: 30/30 passed in 3.94 seconds.
unwrap may overflow when selecting a next round near UINT64_MAX;
that boundary needs a validity guard and a focused regression check.
receive takes const TCPSenderMessage&, unlike the starter's by-value API.
This public-interface deviation remains a submission-compliance issue.

## AI Assistance
Codex translated materials, explained numbering, ISN, ACK/FIN and windows,
suggested optional ISN state, and provided the wrap expression.
It gave unwrap boundary hints and receiver/GDB debugging guidance.
It also inspected code and drafted this report, with a Chinese archive.
I implemented the lab code with that assistance; mastery is not implied.
