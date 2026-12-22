# Runtime refactoring plan

1. **Schedule records.** Move the schedule reader and writer together.
   Verify legacy decoding and byte-identical encoding of representative saves.
2. **Prepared bank operations.** Reuse the existing publication scope where
   its checks match. Verify stale, cancelled and consumed operations.
3. **Pack manifests.** Isolate feature validation from loading. Verify
   prerequisite checks and preserve rejection order and diagnostics.
