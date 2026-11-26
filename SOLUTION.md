# MyString implementation

`MyString.hpp` is the C++ source submitted to problem 2493. The live problem
API accepts `cpp` and provides its own harness; no application main is needed.
The CMake executable is the local regression test driver.

The class owns either a 16-byte inline buffer or a heap allocation. Copies
own independent storage; moves transfer ownership and leave an empty source.
Capacity doubles on growth. Resizing below one quarter of heap capacity
reduces the allocation, and resizing to at most 15 restores inline storage.
Reserve can preallocate heap storage even for a short string; the public
capacity of strings of length at most 15 is 15, as specified by the statement.
Append copies aliased input before releasing the original allocation.
Concatenation and copying use explicit lengths to preserve embedded nulls.

Appending has amortized linear cost in the appended data; individual growth,
copying, concatenation, and shrinking require linear work. Access and iterator
operations take constant time. Storage is linear in capacity.

Local validation: 100,000 randomized operations compared with `std::string`,
copy/move independence, self-assignment, self-append, bounds exceptions,
mixed iterator comparisons, SSO transitions, and one million small appends.
The tests pass with AddressSanitizer and UndefinedBehaviorSanitizer.

The supplied submission CLI was repaired by adding its missing `submit_code`
method. No provided local test data was available at the advertised path.

## Judge result

- Submission: 879457 (C++, problem 2493).
- Submitted implementation commit: 362e82423e61ba1448a9ec881fcef5f97e53db77.
- Result: Accepted, all 13 test points and all 8 groups passed.
- Score: 130/130; one of five allowed attempts used.
- Reported maximum memory: 47,337,472 bytes.
- The repository was unchanged throughout submission and result checking.
