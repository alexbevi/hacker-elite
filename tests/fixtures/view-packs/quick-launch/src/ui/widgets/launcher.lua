-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:desktop.software."

local function open()
  return "menu"
end

local function compose(state, count)
  host.menu(1)
  for i = 1, count do
    if host.file_type(i) == 2 and host.title(i) == "File_Copier" then
      host.item(i, "", key .. "version", 10, 42)
      host.row("quick_copy", "", key .. "run.tooltip", 105, 500, 190, 18, 400, 100, "", "copy", true, 255)
      break
    end
  end
  host.row("bad_menu", key .. "category.other", "", 105, 525, 190, 18, 525, 0, "", "duplicate", true, 255)
  return state
end

local function handle(state, _, action)
  if action == "copy" then
    host.launch(key .. "unavailable.title", key .. "unavailable.body")
    host.play("runsoftware.wav", 35)
    return "close"
  end
  if action == "duplicate" then
    host.menu(2)
    host.play("softwaremenu.wav", 50)
    for i = 1, 2 do
      host.row("duplicate", key .. "category.other", "", 300, 525, 190, 18, 525, 0, "", "", false, 255)
    end
  end
  return state
end

return { open = open, compose = compose, handle = handle }
