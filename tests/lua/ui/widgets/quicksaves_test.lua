-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("selection", "hacker-elite:quicksaves", "")
  host.test("dialogs", "hacker-elite:quicksaves", "")
  host.test("replacement", "hacker-elite:quicksaves", "moved-slots")
  return nil
end

local function route()
  assert(host.lookup("quicksaves") == "hacker-elite:quicksaves")
  assert(host.collection() == "slots")
  assert(host.event("quicksaves", "key", "Return", 0, 0, false) == "")
  assert(host.event("quicksaves", "action", "3", 0, 0, false) == "3")
  return nil
end

local function select_slot(state, action, recovery, expected)
  assert(host.handle(state, action, recovery) == state)
  assert(host.command() == "select" and host.argument() == expected)
end

local function selection()
  local state = host.open()
  assert(host.handle(state, "inspect", true) == "" and host.command() == "")
  select_slot(state, "5", true, "5")
  select_slot(state, "2", false, "2")
  return nil
end

local function dialogs()
  local state = host.open()
  local key = "hacker-elite:quicksave."
  local function send(event, present, dated)
    assert(host.step_flags("handle", state, event, false, present, dated) == state)
  end

  host.expect_strings("command", "save", "")
  send("selected", false, false)

  for _, dated in ipairs({ true, false }) do
    local title = dated and "title" or "damaged-title"
    if dated then
      host.stub_string("dialog_date", "long", "Saved date")
      host.expect_three_strings("dialog_text_arg", "title", "timestamp", "Saved date")
    end
    host.expect_strings("dialog_with_args", key .. title, key .. "actions")
    host.expect_strings("choice", key .. "load", "load")
    host.expect_strings("choice", key .. "save", "save")
    host.expect_strings("choice", key .. "delete", "delete")
    host.expect_strings("choice", key .. "cancel", "")
    send("selected", true, dated)
  end

  host.stub_string("dialog_date", "long", "Saved date")
  host.expect_three_strings("dialog_text_arg", "title", "timestamp", "Saved date")
  host.stub_count("dialog_slot", 3)
  host.expect_string_string_integer("dialog_integer_arg", "body", "slot", 3)
  host.expect_strings("dialog_with_args", key .. "title", key .. "saved")
  host.expect_strings("choice", key .. "close", "")
  send("confirmation", false, true)
  return nil
end

local function replacement()
  select_slot(host.open(), "first", true, "1")
  return nil
end

return { cases = cases, route = route, selection = selection, dialogs = dialogs, replacement = replacement }
