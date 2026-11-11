# Tutorial transition ledger

The [machine-readable ledger](tutorial-steps.json) contains every native branch,
exact caption bytes/addresses, durations, flag writes, cursor redirects, highlight
effects and completion predicate. [Recovery context](tutorial.md) identifies the
binary and evidence boundary. This is an inventory, not an implemented Lua API.

The 2026-11-10 setter cross-check corrects chapter 1 step 22 to
`first_message.from`. RunTutorial1 reads offset 0x90, written by Message::SetFrom;
Message::SetSubject writes offset 4. The ledger's branch condition now names
the sender. [Standalone correction](tutorial-chapter-one.md#sender-mapping-correction)
records the independent sender/subject checks and v3 binding.

`Next` and `Latch` show entry writes: 1/0 assign, `=` preserves the previous
value. Conditional entries list each branch in order. Completion uses the cursor
after entry, so an immediate redirect uses its destination predicate. All ordinary
successful completion checks advance one step. Tick first requires chapter-menu
mode to be false. Menu entries switch to chapter 0 and suspend these checks.

## Chapter 1

| Step and semantic ID | Next / Latch | Duration ms | Completion predicate |
| --- | --- | --- | --- |
| 1: desktop.welcome | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 2: desktop.move | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 3: desktop.hardware.open | 0/= | 3000 | `{"equals":{"local_screen":3}}` |
| 4: desktop.hardware.gateway | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 5: desktop.hardware.location | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 6: desktop.hardware.upgrades | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 7: desktop.memory.open | 0/= | 1000 | `{"equals":{"local_screen":6}}` |
| 8: desktop.memory.contents | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 9: desktop.status.open | 0/= | 1000 | `{"equals":{"local_screen":7}}` |
| 10: desktop.status.ratings | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 11: desktop.status.work | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 12: desktop.finance.open | 0/= | 1000 | `{"equals":{"local_screen":9}}` |
| 13: desktop.finance.balance | 1/0 | 2000 | `{"equals":{"next_latch":true}}` |
| 14: desktop.mail.compose | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 15: desktop.software.run | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 16: desktop.location | =/0 | 2000 | `{"equals":{"next_latch":true}}` |
| 17: desktop.clock.speed | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 18: desktop.cpu.tasks | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 19: desktop.map.open | 0/= | 2000 | `{"equals":{"world_map_visibility":2}}` |
| 20: desktop.map.connections | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 21: desktop.map.close | 0/= | 3000 | `{"equals":{"world_map_visibility":1}}` |
| 22: desktop.mail.open | =/0; 1/0 | 2000; 2000 | `{"any":[{"equals":{"local_screen":8}},{"equals":{"next_latch":true}}]}` |
| 23: desktop.mail.welcome | 1/0; 1/0 | 3000; 3000 | `{"equals":{"next_latch":true}}` |
| 24: desktop.missions.queue | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 25: desktop.mission.open | 0/=; 1/0 | 3000; 3000 | `{"equals":{"local_screen":10}}` |
| 26: desktop.mission.details | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 27: desktop.mission.close | 0/= | 3000 | `{"equals":{"local_screen":0}}` |
| 28: desktop.complete | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 29: desktop.menu | 0/= | none | `{"equals":{"next_latch":true}}` |

## Chapter 2

| Step and semantic ID | Next / Latch | Duration ms | Completion predicate |
| --- | --- | --- | --- |
| 1: hack.welcome | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 2: hack.mission.open | 0/0 | 3000 | `{"equals":{"local_screen":10}}` |
| 3: hack.mission.aim | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 4: hack.connection.disconnect | 0/0; =/= | 1000; none | `{"equals":{"connected":false}}` |
| 5: hack.connection.test | 0/0 | 3000 | `{"equals":{"connected":true}}` |
| 6: hack.connection.verify | 1/0; 1/0 | 3000; 3000 | `{"equals":{"next_latch":true}}` |
| 7: hack.connection.opening | 0/0 | 2000 | `{"all":[{"equals":{"remote_host":"128.185.0.4"}},{"equals":{"computer_screen_type":37}}]}` |
| 8: hack.authentication.user-id | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 9: hack.authentication.hack | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 10: hack.software.disconnect | 0/0 | 3000 | `{"equals":{"connected":false}}` |
| 11: hack.software.internal | =/= | 3000 | `{"equals":{"remote_host":"128.185.0.8"}}` |
| 12: hack.internal.credentials | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 13: hack.internal.login | 0/0 | 3000 | `{"all":[{"equals":{"remote_host":"128.185.0.8"}},{"equals":{"computer_screen_type":33}}]}` |
| 14: hack.internal.accepted | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 15: hack.internal.services | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 16: hack.internal.work | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 17: hack.software.upgrades | 0/0 | 3000 | `{"all":[{"equals":{"remote_host":"128.185.0.8"}},{"equals":{"remote_interface_type":9}}]}` |
| 18: hack.software.sales | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 19: hack.software.password | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 20: hack.software.buy-password | 0/0 | 3000 | `{"data_title_exists":"Password_Breaker"}` |
| 21: hack.software.password-installed | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 22: hack.connection.return | 0/0 | 3000 | `{"all":[{"equals":{"remote_host":"128.185.0.4"}},{"equals":{"computer_screen_type":37}}]}` |
| 23: hack.software.run-menu | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 24: hack.software.open-menu | 0/0 | 1000 | `{"equals":{"software_menu_visible":true}}` |
| 25: hack.software.launch-password | =/= | 3000 | `{"task_exists":"Password_Breaker"}` |
| 26: hack.software.password-running | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 27: hack.password.target | 0/= | 3000 | `{"equals":{"connected":false}}` |
| 28: hack.trace.disconnected | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 29: hack.trace.detected | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 30: hack.trace.test-exception | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 31: hack.hack.prepare | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 32: hack.trace.warning | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 33: hack.trace.shop | 0/= | 3000 | `{"all":[{"equals":{"remote_host":"128.185.0.8"}},{"equals":{"remote_interface_type":9}}]}` |
| 34: hack.trace.select | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 35: hack.trace.versions | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 36: hack.trace.buy | 0/= | 3000 | `{"data_contains":{"title":"Trace_Tracker","requested_version":2.0,"accept_negative_version":true}}` |
| 37: hack.trace.launch | 0/0 | 3000 | `{"task_exists":"Trace_Tracker"}` |
| 38: hack.trace.running | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 39: hack.route.prepare | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 40: hack.route.bounce | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 41: hack.route.disconnect | 0/= | 1000 | `{"equals":{"connected":false}}` |
| 42: hack.route.map | 0/= | 1000 | `{"equals":{"world_map_visibility":2}}` |
| 43: hack.route.explain | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 44: hack.route.internic | 0/= | 3000 | `{"route_contains":"458.615.48.651"}` |
| 45: hack.route.public | 0/= | 3000 | `{"any":[{"route_contains":"234.773.0.666"},{"equals":{"route_size":1}}]}` |
| 46: hack.route.internal | 0/=; 1/0 | 3000; 3000 | `{"any":[{"route_contains":"128.185.0.8"},{"equals":{"route_size":1}}]}` |
| 47: hack.route.target | 0/=; 1/0 | 3000; 3000 | `{"any":[{"route_contains":"128.185.0.4"},{"equals":{"route_size":1}}]}` |
| 48: hack.route.ready | 1/0; 1/0 | 3000; 3000 | `{"equals":{"next_latch":true}}` |
| 49: hack.route.connect | 0/= | 3000 | `{"equals":{"remote_host":"128.185.0.4"}}` |
| 50: hack.connection.bypass | =/= | 1000 | `{"all":[{"equals":{"remote_host":"128.185.0.4"}},{"equals":{"computer_screen_type":37}}]}` |
| 51: hack.password.start | 0/= | 1000 | `{"task_exists":"Password_Breaker"}` |
| 52: hack.password.target-again | =/= | 3000 | `{"all":[{"equals":{"remote_host":"128.185.0.4"}},{"equals":{"computer_screen_type":33}}]}` |
| 53: hack.authentication.success | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 54: hack.files.open | 0/= | 3000 | `{"all":[{"equals":{"remote_host":"128.185.0.4"}},{"equals":{"remote_interface_type":6}}]}` |
| 55: hack.files.objective | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 56: hack.files.copier-start | 0/= | 1500 | `{"task_exists":"File_Copier"}` |
| 57: hack.files.target | =/= | 1500 | `{"all":[{"task_exists":"File_Copier"},{"equals":{"file_copier_phase":1}}]}` |
| 58: hack.files.copying | =/= | 3000 | `{"all":[{"task_exists":"File_Copier"},{"equals":{"file_copier_phase":2}}]}` |
| 59: hack.files.memory | =/= | 3000 | `{"equals":{"local_screen":6}}` |
| 60: hack.files.pickup | =/= | 1000 | `{"all":[{"equals":{"target_program_exists":true}},{"equals":{"target_program_name":"File_Copier"}}]}` |
| 61: hack.files.store | =/= | 1500 | `{"data_title_exists":"Uplink test data"}` |
| 62: hack.connection.leave | =/= | 1500 | `{"equals":{"connected":false}}` |
| 63: hack.logs.cleanup | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 64: hack.logs.records | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 65: hack.logs.traces | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 66: hack.mission.reopen | 0/= | 3000 | `{"equals":{"local_screen":10}}` |
| 67: hack.mission.reply | =/= | 1000 | `{"equals":{"local_screen":11}}` |
| 68: hack.mission.attach | =/= | 3000 | `{"all":[{"equals":{"local_screen":11}},{"equals":{"composer_message_exists":true}},{"equals":{"composer_attachment_exists":true}},{"equals":{"composer_attachment_title":"Uplink test data"}}]}` |
| 69: hack.mission.send | =/= | 1000 | `{"equals":{"local_screen":0}}` |
| 70: hack.mission.complete | 1/0 | 1500 | `{"equals":{"next_latch":true}}` |
| 71: hack.mission.payment | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 72: hack.mission.rating | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 73: hack.mission.future | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 74: hack.complete | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 75: hack.menu | 0/= | none | `{"equals":{"next_latch":true}}` |

## Chapter 3

| Step and semantic ID | Next / Latch | Duration ms | Completion predicate |
| --- | --- | --- | --- |
| 1: future.welcome | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 2: future.internal.connect | 0/= | 3000 | `{"equals":{"remote_host":"128.185.0.8"}}` |
| 3: future.internal.login | =/= | 1000 | `{"all":[{"equals":{"remote_host":"128.185.0.8"}},{"equals":{"computer_screen_type":33}}]}` |
| 4: future.missions.open | =/= | 3000 | `{"all":[{"equals":{"remote_host":"128.185.0.8"}},{"equals":{"remote_interface_type":4}}]}` |
| 5: future.missions.available | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 6: future.clock.accelerate | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 7: future.missions.payment | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 8: future.missions.rating | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 9: future.missions.neuromancer | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 10: future.missions.eligibility | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 11: future.missions.close | 0/= | 1000 | `{"all":[{"equals":{"remote_host":"128.185.0.8"}},{"equals":{"computer_screen_type":33}}]}` |
| 12: future.help.intro | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 13: future.help.open | 0/= | 1000 | `{"all":[{"equals":{"remote_host":"128.185.0.8"}},{"equals":{"computer_screen_name":"Help/"}}]}` |
| 14: future.help.security | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 15: future.help.reference | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 16: future.help.tools | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 17: future.help.close | 0/= | 1000 | `{"all":[{"equals":{"remote_host":"128.185.0.8"}},{"equals":{"computer_screen_name":"Internal Services Main Menu"}}]}` |
| 18: future.gateway.intro | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 19: future.gateway.capacity | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 20: future.gateway.open | 0/= | 1000 | `{"all":[{"equals":{"remote_host":"128.185.0.8"}},{"equals":{"remote_interface_type":32}}]}` |
| 21: future.gateway.options | 1/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 22: future.gateway.exchange | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 23: future.gateway.privacy | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 24: future.gateway.seizure | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 25: future.gateway.restart | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 26: future.gateway.security | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 27: future.gateway.destroy | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 28: future.complete | =/0 | 3000 | `{"equals":{"next_latch":true}}` |
| 29: future.menu | 0/= | none | `{"equals":{"next_latch":true}}` |
