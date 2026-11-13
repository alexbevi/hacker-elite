# Installed localization acceptance

## L4b1 font preparation, 2026-11-12

Runtime `8fb1244`, base 0.124.0 and runtime contract v123 are unchanged by the
L4a documentation commit `ac125af`. These checks use the installed application,
base pack and ICU data from `out/dev`, running from /tmp on Intel macOS 26.7.1,
Cocoa/Metal and dummy audio. Profiles, retirement and preferences use separate
disposable directories. No personal profile is opened.

An initial en-xa launch with Arial Unicode as its only fallback exits before
login with a missing-glyph diagnostic at UTF-8 byte 0 of login.new-user.label.
That entry starts with U+27E6. The installed shape probe reproduces the failure
with `⟦A⟧`. Adding Apple Symbols makes that sample shape successfully. Both fonts
are explicit local inputs; the application does not discover system fallbacks.

| Font | Bytes | SHA-256 |
| --- | --- | --- |
| /System/Library/Fonts/Supplemental/Arial Unicode.ttf | 23,278,008 | 876af2cd4854644e7f3e7feb2f688997fdb3343c6df6693611209c9dfb47ccec |
| /System/Library/Fonts/Apple Symbols.ttf | 897,936 | 99b1a177669c568bcb157c107ea4ba0f1f60c77021df990cc5c1d7afa3863b92 |

The shape probe also accepts a string containing all 101 distinct non-newline/
tab characters from the current English and en-xa message text, using these two
fonts. That checks this character set, not arbitrary player input, contextual
shaping in every message, line fit or another language's coverage.

Append these options to the installed `--login` invocation:

```sh
--locale en-xa --localized \
  --fallback "/System/Library/Fonts/Supplemental/Arial Unicode.ttf" \
  --fallback "/System/Library/Fonts/Apple Symbols.ttf"
```

Both layouts use their existing guarded retail data, explicit map variant,
installed ICU/base paths and `--startup login`. Each smoke check adds
`--smoke-test` and exits zero with empty stdout/stderr after rendering the login
frame. All four active-profile directories remain empty.

| Retail layout / map | Locale | Localized layout | Installed frame |
| --- | --- | --- | --- |
| macos / original | en | Yes | Pass |
| macos / original | en-xa | Yes | Pass |
| windows-linux / defcon | en | Yes | Pass |
| windows-linux / defcon | en-xa | Yes | Pass |

A normal en-xa launch with both fonts remains live with an empty log. While its
PID is confirmed live, desktop attachment by exact installed bundle path times
out after 20 seconds. No usable window screenshot or input controls are returned.
The owned disposable process then exits zero after SIGTERM. An earlier attachment
attempt occurred during the failed single-font launch; it cannot establish a
live-window limitation. The successful launch's timeout does establish that the
current attachment attempt could not perform the walkthrough.

## Remaining proof

L4b1 supplies font preparation and current installed startup-frame checks only.
No complete onboarding, Desktop traversal, visual-fit inspection, restore, custom
catalog flow, physical/IME input, audible output or native runtime comparison is
established here. The 179 en-xa fallbacks remain explicit in the
[current inventory](../runtime-inventory.md#examples-text-and-provenance).
L4b/M14b5 requires the installed onboarding/Desktop journey and measured expansion/
fallback/fit results. T13c/T5b's missing-row, interaction and listening gates and
the platform gates remain open. Keep both plans and their progress records.
