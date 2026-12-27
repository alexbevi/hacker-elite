-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("actions", "hacker-elite:mail-composer", "")
  host.test("pickers", "hacker-elite:mail-composer", "")
  host.test("replacement", "hacker-elite:mail-composer", "alternate-composer")
  return nil
end

local function route()
  assert(host.lookup("pane.composer") == "hacker-elite:mail-composer")
  assert(host.snapshot() == "mail-draft" and host.collection() == "")
  assert(host.event("pane.composer", "action", "send", 0, 0, false) == "send")
  assert(host.event("pane.composer", "key", "Keypad Enter", 0, 0, false) == "return")
  assert(host.event("pane.composer", "key", "Backspace", 0, 0, true) == "backspace")
  return nil
end

local function expect(action, command, contacts, files, editing, argument)
  local state = host.open()
  local result = host.actions(state, action, contacts or false, files or false, editing or false)
  assert(host.command() == command and host.argument() == (argument or ""))
  assert(result == (command == "" and "" or state))
end

local function actions()
  expect("clear", "clear", true, true, false, " ")
  expect("close", "close")
  expect("send", "send", true, false)
  expect("send", "", false, false, true)
  for key, command in pairs({ tab = "next", backspace = "erase", escape = "empty", ["return"] = "newline" }) do
    expect(key, command, false, false, true)
    expect(key, "")
  end
  return nil
end

local function pickers()
  expect("files", "files", true, false)
  expect("contacts", "contacts", false, true)
  expect("files", "hide-files", true, true)
  expect("contacts", "hide-contacts", true, true)
  expect("selected-file", "attach", true, true)
  expect("selected-contact", "address", true, true)
  expect("selected-contact", "", false, true)
  expect("selected-file", "", true, false)
  return nil
end

local function replacement()
  expect("reset", "clear")
  expect("back", "close")
  expect("send", "")
  expect("choose", "files")
  return nil
end

return { cases = cases, route = route, actions = actions, pickers = pickers, replacement = replacement }
