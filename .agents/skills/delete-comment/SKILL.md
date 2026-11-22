---
name: delete-comment
description: Audit comments in named Hacker Elite files, move non-obvious decisions into ADRs, and remove legacy allowances from the comment ratchet. Use for /delete-comment or a scoped comment cleanup.
---

# Delete comments

Use the requested files or subsystem. If scope is unclear, settle it before
removing comments or enrolling more files in the lint. Read the owning
contract and follow the callers before deciding what a comment does.

Classify each prose comment.

- **Tautology** repeats the code. Delete it.
- **Stale** describes behavior or constraints that callers no longer have. Delete it.
- **Excuse** defends a concrete implementation shortcut. Delete it and file a
  defect with the affected path, observable consequence, and acceptance
  criteria. If this checkout has no issue tracker, record the defect in the
  repository's open-defects list and report where it was filed.
- **Decision Record** explains a consequential choice, constraint, or ownership
  boundary. Move the reason and consequences into a linked ADR. Update an
  existing ADR when it already owns the decision.

Preserve licenses, attribution, and directives consumed by tooling. Verify
those special cases from their consumers. Keep comment deletion separate from
implementation repairs.

For C/C++ files enrolled in [the ratchet](../../../tools/comment_baseline.json),
run `python3 tools/comment_ratchet.py --prune` after deletion and then
`python3 tools/comment_ratchet.py` to verify. Enroll new files only within the
agreed lint scope. Allowances for already enrolled files can only shrink.
Use the [test selection policy](../../../docs/TESTING.md) to verify the change.

Report category counts, decision and issue links, and the number of removable
whole lines. Count trailing or embedded comments separately because deleting
their text can leave the source line in place.
