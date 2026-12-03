# Checkpoint 1 Writeup
My name: Tim
SUNet ID / lab attendance: Not applicable; independent study.
Time spent: About 3-5 hours (my estimate): 1-2 hours on design,
1-2 hours on the first implementation, and about 1 hour on finishing.
## Structure and Design
I store pending fragments in a std::map keyed by their starting index.
Each entry contains a half-open interval [left, right) and its bytes.
I clip incoming data to the receive window, whose left edge is the
next unassembled index and whose width is Writer::available_capacity().
I scan existing intervals and insert only uncovered pieces of the input.
Stored fragments do not overlap; adjacent fragments need not be merged.
I push consecutive fragments to ByteStream immediately and erase them.
I record the original EOF index before clipping and close the writer
when the next unassembled index reaches that endpoint.
I compute pending bytes by summing fragment sizes when queried (O(k)).
The map key, stored left endpoint, and next unassembled index include
redundant state; deriving values would reduce consistency obligations.

## Alternative Design Choices
I considered a plain string, but rejected an approach that repeatedly
removes its consumed prefix because it shifts the remaining characters.
I considered a queue, but its FIFO interface cannot insert in the middle.
I considered a vector<char> with left/right positions. I was concerned
about reclaiming consumed space and bounding memory while advancing the
window; periodic compaction would add copying and implementation work.
I chose map intervals for ordered traversal and explicit gap handling.
I did not implement or benchmark the rejected alternatives.
The current scan may visit many fragments; it is not purely logarithmic.

## Implementation Challenges
Clipping, overlap subtraction, and keeping cursor bounds correct were
error-prone. A stored interval could move cursor beyond right_index.
My old cursor != right_index check then allowed a reversed iterator
range in a string constructor, which threw std::length_error.
With GDB catch throw and bt, I located the construction and changed the
condition to cursor < right_index, requiring a nonempty forward range.

## Validation and Remaining Limitations
My check1 run passed all 18 tests. I also ran format and tidy.
Latest measured throughput: 105.62 Gbit/s without overlap and
10.59 Gbit/s with 10x overlap; these are individual benchmark runs.
No functional failures are currently known from those tests.
Index calculations still narrow to int; large indices need review.
I intentionally retain a const-reference insert parameter to avoid copying
and an exploratory test case; the public signature differs from the starter.
I removed the cached pending count to follow the no-extra-state guidance.
The private-network hands-on component remains deferred, not completed.
AI assistance: design discussions, C++ usage, GDB commands, debugging
hints, an exploratory test, pending-count refactoring, and this writeup.
