# Runtime refactoring plan

1. **Prepared bank operations.** Reuse the existing publication scope where
   its checks match. Verify stale, cancelled and consumed operations.
2. **Pack manifests.** Isolate feature validation from loading. Verify
   prerequisite checks and preserve rejection order and diagnostics.
