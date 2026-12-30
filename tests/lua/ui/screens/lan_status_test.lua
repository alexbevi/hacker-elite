-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("entry_actions", "hacker-elite:lan-status", "")
  return nil
end

local function entry_actions()
  local state = host.open()
  local function expect(action, page, command)
    local result = host.resolve(state, action, false, page)
    assert(result == (command == "" and "" or state))
    assert(host.command() == command and host.argument() == "")
  end

  for page, command in pairs({
    ["main-server"] = "authenticate",
    ["log-server"] = "password",
    ["terminal-welcome"] = "password",
    authentication = "authenticate",
  }) do
    expect(page, page, command)
    expect("return", page, command)
    expect("modem-welcome", page, "")
  end
  expect("modem-welcome", "modem-welcome", "password")
  expect("return", "modem-welcome", "")
  expect("return", "terminal", "")
  expect("return", "", "")
  expect("enable", "", "enable-locks")
  expect("disable", "", "disable-locks")
  expect("enable", "authentication", "")
  expect("return", "modem", "")
  for _, kind in ipairs({"modem", "file-server", "terminal"}) do
    assert(host.resolve(state, "arrive", false, kind) == state)
    assert(host.command() == "")
  end
  for kind, command in pairs({modem = "password", terminal = "status", hub = "status"}) do
    assert(host.resolve(state, "arrive", true, kind) == state)
    assert(host.command() == command and host.argument() == "")
  end
  for kind, id in pairs({authentication = "lan-locks", bridge = "lan-bridge"}) do
    for _, enable in ipairs({true, false}) do
      assert(host.resolve(state, "lock-confirmation", enable, kind) == state)
      local key = "hacker-elite:desktop." .. id .. (enable and ".enabled" or ".disabled")
      assert(host.command() == "confirm" and host.argument() == key)
    end
  end
  local function expect_page(phase, kind, command, variant)
    assert(host.select_page(state, "admission", phase, kind) == state)
    assert(host.command() == command and host.argument() == variant)
  end
  expect_page("pending", "modem", "shared", "modem-welcome")
  expect_page("pending", "terminal", "shared", "terminal-welcome")
  expect_page("granted", "authentication", "shared", "lock-dialog")
  for _, kind in ipairs({"modem", "terminal", "authentication"}) do
    expect_page("open", kind, "node", "")
  end
  return nil
end

return {cases = cases, entry_actions = entry_actions}
