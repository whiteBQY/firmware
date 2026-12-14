# Field Huddle Engineering · storage review
Borys Kindrat · 2026-12-14 · develop ca22ccb · host regression evidence

Run python3 run.py /path/to/firmware /path/to/nanopb-0.4.9.1 with GCC, G++, Git and tar. Use a Linux host with Python 3. The probe extracts the pinned upstream functions, compiles all three changes separately and together under UBSan and replays the same deterministic inputs. Local temporary files only. No board, flash driver, encryption or full firmware qualification. See results.txt. These are three proposed changes to the same storage subsystem. Recheck upstream head and tests before merging.

### FH-UP-004 · Preserve the previous file on failed encoding
For a fullAtomic write, save a two-field test protobuf with four encoded bytes into a two-byte output budget. Actual Nanopb writes the first field then fails. NodeDB::saveProto returns false but SafeFile::close currently renames the intact prefix over the good file. encode.patch passes the producer result to close and discards the temporary file on failure. The old file survived after the patch. Success and forced rename failure controls passed. This extends earlier work on close result handling (#11429). When fullAtomic is false the original is removed before writing and cannot be recovered this way.

### FH-UP-005 · Reject incomplete temporary file readback
Write one byte followed by a repeated byte pair. Truncate to one byte before verification. The lost pair cancels under XOR for every possible byte. All 256 constructed cases were accepted before length.patch and none after. A normal single-byte write still succeeds. This checks completeness only. It cannot detect every same-length corruption. Separate from stale temporary file cleanup in #11428.

### FH-UP-006 · Stop before writing when the size calculation fails
Both backupPreferences and saveNodeDatabaseToDisk ignore pb_get_encoded_size's return value. Nanopb only assigns its output on success. The adapter returns a defined sentinel size even on failure so the old path can be exercised deterministically. Both callers attempted writes with a failed size calculation under both save outcomes. size.patch stopped all four attempts and preserved dirty state and cleanup. Four successful-sizing controls passed. No claim that a real board encountered this condition.

### FH-RL-004 · Unresolved multi-file boundary
The original saveToDiskNoRetry function with segment adapters failed one write at each of four positions in turn. After reopening the files, three had new state and one retained old state each time, even with all three patches. This is a single pass, not a complete retry sequence or a power-loss test. Hold transactional release until restart and recovery are tested. Do not promote mixed states as a passing invariant.
