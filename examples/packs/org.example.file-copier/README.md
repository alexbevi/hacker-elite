# Fast file copies

Replace org.hackerelite.base:tasks.file-copier through file-copier-v1. The
selected rule halves the native required work and uses at least one unit.
That minimum deliberately differs from the default's zero-work target, which
completes on its first positive work unit. Source checks, hidden tasks,
disconnect handling and placement outcomes retain the default behavior.
There is no UI flow or retail data in this pack. Task/window integration and
actual copying remain separate migration work.
