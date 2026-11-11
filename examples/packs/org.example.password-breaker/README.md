# Two-unit Password Breaker

This original gameplay example replaces `org.hackerelite.base:tasks.password-breaker`
with two work units per secret byte and no random draws. It deliberately differs
from native Uplink. It preserves visibility/target checks, cursor retention and
next-unit completion through the same public API as the default rule.

The rule is directly testable now. Live task admission and the C++ tool window
are still pending; selecting this pack does not make the tool runnable yet.
No UI flow, strings, account authority or saved format is replaced.

Run from the repository root after building password-breaker-contract:

```sh
python3 tests/password_breaker.py build/dev/password-breaker-contract \
  build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat \
  packs/org.hackerelite.base
```

The test compares default numeric/work vectors, checks this replacement
independently, and rejects malformed or failed providers without fallback.
See [the API](../../../docs/CONTENT_PACKS.md#password-breaker-rule).
