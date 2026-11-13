# File mission acceptance

This authored replacement requires uncompressed version-2 data of type 1, at
least six memory units and software type zero. The native default checks only
the exact title and zero encryption after recipient/body matching.

After building/installing the dev preset, run the candidate contract with the
installed example:

```sh
python3 tests/file_mission.py build/dev/file-mission-contract \
  out/dev/share/hacker-elite/icu/icudt79l.dat \
  out/dev/share/hacker-elite/packs/org.hackerelite.base \
  --example out/dev/share/hacker-elite/examples/packs/org.example.file-mission
```

The C++ evaluator uses the same public API for both providers. Live Send delegates
file acceptance to the selected evaluator, then world.mail supplies the result
effects. The command above isolates candidate acceptance; it does not exercise
the composer, deferred dispatch or existing views.

See [the API](../../../docs/CONTENT_PACKS.md#file-mission-acceptance) and
[native evidence](../../../docs/evidence/mission-mail.md). Lua locals are not
persistent mission state. The example adds no UI or catalog overrides.
