# Selected first-time startup

The [startup module](../../packs/hacker-elite/src/app/startup.lua) chooses
the destination and flag. [Frontend](../../src/app/frontend.cpp) prepares
screens, reads the roster and writes preferences.

## Native and source evidence

Fresh read-only Ghidra queries identify /Users/alex/Uplink.gpr, exact program
/Linux/uplink.bin.x86, x86:LE:32:default, gcc, base 0x08048000 and 6,710 functions.
Analysis is complete and idle. Imported and freshly hashed on-disk SHA-256:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision 1792877132011:770c9b27:3 reports unsaved false. Manager status,
instances, metadata, Program Information and PID 9614 project handles establish
selection. Doctor retains its basename/program-path mismatch; other checks pass.
No native runtime execution or Ghidra mutation was performed.

| Anchor | Observed contract |
| --- | --- |
| Options::CreateDefaultOptions, 0x080fb980 | Bootstrap absent game_firsttime from ListExistingGames: true for an empty roster, false otherwise. Seed missing version 155 separately. |
| Run_MainMenu, 0x080fda70 | For current version and flag 1, run screen 3 and schedule Script30 after 2000 ms. Other paths enter login or handle older patches. No roster scan occurs here. |
| LoginInterface::NewGameClick, 0x080ec110 | Set true, enter screen 3 and start its timer; music is a separate dependency. |
| ScriptLibrary::Script42, 0x0805fd80 | Ensure the local HUD exists, clear first-time, then enter remote page 6. |

Absent first-time preferences use the active roster; listing failure prevents
selection. Writes follow screen installation. New User sets true; explicit return,
resume, gateway/boot completion and logoff clear false. Extra clears deliberately
extend the proven native Script42 boundary. Storage reports write failures.

## Standalone ownership

Normal launch selects SDL_GetPrefPath("HackerElite", "HackerElite") for its
application settings and profile directories. Configured developer login uses
its supplied settings directory or the application default. The saved first-time
preference and roster choose startup; there is no CLI selection override.
The asset-free smoke window never discovers or writes preferences.

The [entry contract](../content/runtime.md#first-time-startup) separates
startup retry from settings-only retry. The [store](firsttime-preferences.md)
is single-writer and does not guarantee recovery from power loss.

## Compatibility and validation

The preference file format is unchanged. [Lua cases](../../tests/lua/ui/startup_test.lua)
cover the default and replacement decisions. [Frontend checks](../../tests/startup_routing.cpp)
use disposable settings and profiles to exercise saved and absent flags,
failed reads, invalid routes, destination preparation, rejected preference
decisions, settings-only retry and fresh-process restoration.
They do not establish physical-input or audiovisual parity.
