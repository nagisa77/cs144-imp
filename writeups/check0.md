# Checkpoint 0 Writeup

My name: Tim

My SUNet ID: Not applicable; I am studying the course independently.

I collaborated with: No human collaborators. I received AI assistance as described below.

I would like to credit/thank these classmates for their help: None.

This lab took me about 2 hours to do (my own estimate). I did not attend the lab session.

## What I learned

No particular surprising result stood out to me.

## ByteStream implementation and design choices

I used a `std::queue<std::string>` to store the buffered data as string chunks, together with an offset into the current front chunk. `peek()` constructs a `std::string_view` over the front string and returns the unconsumed suffix. It does not copy the characters or require the entire stream to be contiguous.

For a partial `pop()`, I advance the front offset. When a chunk is fully consumed, I remove it from the queue and reset the offset. A `pop()` can consume multiple chunks. This avoids repeatedly erasing and shifting the remaining characters in a partially consumed string.

I track cumulative bytes pushed and popped. The buffered byte count is their difference, and available capacity is total capacity minus that difference. This avoids maintaining a separate available-capacity field that can become inconsistent with the counters. A stream is finished when the writer is closed and these two cumulative counts are equal.

`push()` limits accepted data to available capacity and does not enqueue a chunk when the accepted string is empty. The implementation copies accepted characters into queued strings; `peek()` only creates a view, and `pop()` advances an offset or removes completed chunks. I chose this approach for its relatively low overhead and straightforward FIFO structure. Correctly maintaining the front offset and counters was nevertheless error-prone.

During implementation, I initially considered a queue of individual characters. With AI guidance, I changed to string chunks because `peek()` needs a view of contiguous characters. I did not independently benchmark alternative designs.

## Measurements and test results

The run of `cmake --build build --target check0` that I reported passed all 11 tests, including the bug-checker build, webget, basic/capacity/one-write/two-write/many-write/stress tests, the no-skip check, the optimized build, and the speed test.

Measured ByteStream throughput in that run:

| Pop length | Throughput |
| --- | --- |
| 4096 bytes | 69.52 Gbit/s |
| 128 bytes | 71.89 Gbit/s |
| 32 bytes | 28.65 Gbit/s |

All three exceeded the required 0.1 Gbit/s. The reported total test runtime was 5.26 seconds; this is not the time spent implementing the lab.

## Implementation challenges

Debugging was the main difficulty for me. The failures included:

- Confusing available capacity with used capacity when truncating a push.
- Failing to advance or reset the front offset correctly after a pop.
- Handling the exact boundary where a pop consumes an entire chunk.
- Calculating the remaining bytes in a partially consumed chunk when popping across chunks.
- Accidentally enqueuing an empty string after truncating a nonempty input to zero bytes.
- Returning a string view referring to a temporary string produced by `std::string::substr()`.
- Reading only part of the HTTP response instead of continuing to EOF in webget.

I received many hints from AI when locating problems. For future work, I am considering trying to reproduce and inspect failures myself before asking AI for a hint. I am still uncertain how to balance learning to debug independently against using AI to work efficiently.

## Remaining bugs and limitations

I am not aware of any remaining bugs exposed by the supplied tests, which all passed in the reported run. This does not establish correctness for every possible usage outside the tested cases.

Section 4.2, the email exercise, was not performed because I could not carry it out under my available conditions. It is recorded as condition-limited and excluded from my personal practical-completion scope, rather than marked as successfully performed. Sections 4.1 and 4.3 were completed.

No formal Stanford submission or autograder registration is claimed by this report.

## External and AI assistance

I received help from ChatGPT with the following questions and prompts:

- Explaining the assignment and providing a Chinese translation of the supplied Checkpoint 0 PDF.
- Preparing the Linux/remote development environment, cloning and building the official framework, and configuring the editor. This setup assistance is separate from my implementation work.
- Explaining construction of `TCPSocket`, the distinction between an address service/port and an HTTP path, string concatenation, and `std::string_view` usage and lifetime.
- Explaining RAII, the framework's descriptor-destruction chain, TCP connections, reading/writing through file descriptors, and the difference between temporary lack of data and EOF.
- Suggesting that webget should keep reading until EOF after a failed webget test.
- Discussing the distinction between the writer being closed and the reader being finished.
- Suggesting string chunks rather than individual queued characters, and using a front offset for partially consumed chunks.
- Explaining buffered bytes, cumulative counters, available capacity, and their invariants.
- Giving hints for the failing capacity, exact-boundary, empty-string, and stress-test cases.
- Providing GDB commands for running an individual test, setting breakpoints, catching exceptions, viewing variables, and inspecting the call stack.
- Explaining clang-tidy diagnostics, including narrowing conversion of a length to `int`, and suggesting type deduction with `auto`.
- Organizing my filled-in Chinese answers and the recorded results into this report.

The assistance included small syntax examples and code fragments as well as conceptual explanations and debugging hints. My implementation was developed with that assistance; I do not describe it as a completely independent solution.

## Optional feedback

I had unexpected difficulty with: The number of test cases and diagnosing their failures.

I think this lab could be improved by: No suggestion at present.

I am unsure about: How to balance independent debugging practice and seeking AI hints, as noted above. No other question was reported.

New test contribution / Pull Request URL: None.
