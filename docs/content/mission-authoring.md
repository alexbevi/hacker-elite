# Author a file mission

Start with a machine, unencrypted file and employer mailbox that already exist
in your test world. The values below come from the
[synthetic Desktop fixture](../../tests/mission_packs.py). Change them to match
your world. Use a separate pack ID for each independently published pack.

## Create the pack

In a new `relay` directory, save this as `manifest.json`.

```json
{
  "format_version": 1,
  "id": "org.example.file",
  "version": "1.0.0",
  "title": "Relay survey",
  "requires": ["catalogs-v1", "behaviors-v1", "messageformat-v1", "mission-contributions-v1"],
  "default_locale": "en",
  "catalogs": {"en": "locales/en.json"},
  "provenance": {"author": "Example author", "license": "CC0-1.0", "source": "Original mission"},
  "script_api": 1,
  "lua": "5.5",
  "dependencies": {},
  "replacements": {},
  "missions": {"relay": "survey"},
  "behaviors": {
    "survey": {
      "script": "scripts/survey.lua",
      "state_schema": null,
      "exports": {
        "offer": {"function": "offer", "arguments": ["integer"], "result": "nil"},
        "evaluate": {"function": "evaluate", "arguments": ["string", "string", "boolean"], "result": "boolean"}
      }
    }
  }
}
```

Save the offer and delivery rule as `scripts/survey.lua`. The last three
offer arguments set the viewing rank, acceptance rank and reward in credits.

```lua
local text = "org.example.file:"
return {
    offer = function(date)
        host.file_offer("128.185.0.4", "Uplink test data", "internal@Uplink.net",
            text .. "employer", text .. "title", text .. "public", text .. "briefing", 1, 2, 71)
        return nil
    end,
    evaluate = function(required, attached, encrypted)
        return attached == required and not encrypted
    end
}
```

Save the display text as `locales/en.json`. The qualified IDs in Lua stay
the same across languages.

```json
{
  "format_version": 1,
  "locale": "en",
  "messages": {
    "employer": "Survey Office",
    "title": "Recover the relay survey",
    "public": "An archival file is needed.",
    "briefing": {
      "format": "icu-mf1",
      "text": "Send {target_file} to {contact}.",
      "arguments": {"target_file": "string", "contact": "string"}
    }
  }
}
```

## Validate and play

Point `base` at the base pack and `icu` at the ICU data file from your build
or installation. Run these commands with the matching binaries on your path.

```sh
hacker-elite-pack-probe --validate-missions 123 "$base" ./relay --icu "$icu"
hacker-elite --play --pack ./relay --profiles ./relay-profiles
```

Create a new agent with the pack enabled. Open the Internal Services mission
board after reaching the acceptance rank. Accept the job, log off to save, then quit.
Add `"fr": "locales/fr.json"` to the manifest's `catalogs`, and create this
partial catalog as `locales/fr.json`.

```json
{"format_version": 1, "locale": "fr", "messages": {"title": "Rapport du relais"}}
```

```sh
hacker-elite-catalog-probe --coverage fr ./relay --icu "$icu"
hacker-elite --play --pack ./relay --profiles ./relay-profiles --locale fr
```

Reopen the agent. In the mission pane, confirm the translated title and the
English briefing. Reply from that assignment with the named file attached.
Confirm the reward in Finance and the removal of the assignment. A wrong file
leaves it open. The [Desktop checks](../TESTING.md#authored-mission-packs)
run this path with two independent jobs, including a two-report claim.

See the [offer and deadline contract](missions.md#mission-contribution-offer-preparation)
and [catalog contract](catalogs.md) for additional fields and translation packs.
