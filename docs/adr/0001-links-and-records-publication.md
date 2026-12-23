# 0001. Keep Links and Records publication in the session and Desktop

The Links and Records views can fail to prepare resources and controls. A
record view can also outlast a grant or show an older copy of the same record.
The player should keep the current page and game state when preparation or
authority checks fail.

## Ownership and publication

Desktop owns shared input dispatch and overlays. It keeps the shared UI
services and GameSession alive longer than FilteredList, its Links source
and RemoteView.
The [record browser](../content/records.md#record-browser-view) uses a RemoteView
snapshot so reloading its layout cannot repeat the access event.
GameSession also outlives its single-use Records candidates.

Desktop preflights the selected Lua layout and draws the candidate list
before publication. The source binds the published revision and access
epoch without allocating or calling Lua. When a link removal
changes the visible list, prepare the rows and captions first, then validate
and commit the session change before swapping the rows and updating the
scrollbar. This keeps a failed session commit from publishing the new list.
A row click supplies an intent. Desktop rechecks the row and prepares the
actual dial, including the connection transition.

Only GameSession constructs a HostRecordView. It retains the original fields
and stable record ID alongside the read-only display. Commit checks the
original fields and ordinal before copying displayed values. The session
publishes the record bank, paired access logs, and authentication view
together under the captured world and authority checks.

## Saved record field order

Saved record maps have no field insertion history. Display Name, Account Number,
Password, and Security first when present, followed by the other fields in map
order. This gives the common company and bank fields a stable display order
without requiring an insertion-history field in saves.

[Records contract](../content/records.md#bank-administration-records) ·
[Company Links contract](../content/authentication.md#ordinary-target-interface)
