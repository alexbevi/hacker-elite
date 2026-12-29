-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("shortcuts", "hacker-elite:desktop-reload", "")
  host.test("precedence", "hacker-elite:desktop-reload", "")
  return nil
end

local function shortcuts()
  local targets = "quicksaves task cpu page compact-map notices header toolbar layers"
  assert(host.reload_target(true, true, true, targets) == "quicksaves")
  assert(host.reload_target(true, true, false, targets) == "cpu")
  assert(host.reload_target(false, true, true, targets) == "toolbar")
  assert(host.reload_target(true, false, true, targets) == "layers")
  assert(host.reload_target(true, false, false, targets) == "header")
  assert(host.reload_target(false, true, false, targets) == "compact-map")
  assert(host.reload_target(false, false, true, targets) == "notices")
  assert(host.reload_target(false, true, false, "page") == "")
  assert(host.reload_target(true, false, false, "expanded-map") == "")
  return nil
end

local function precedence()
  local targets = {
    "page lan-overlay pane launcher gateway inspection task expanded-map",
    "page lan-overlay pane launcher gateway inspection expanded-map",
    "page lan-overlay pane gateway inspection expanded-map",
    "page lan-overlay pane inspection expanded-map",
    "page lan-overlay pane expanded-map",
    "page lan-overlay expanded-map",
    "page lan-overlay",
    "page",
    "lan-overlay",
    "",
  }
  local expected = { "task", "launcher", "gateway", "inspection", "pane", "expanded-map", "lan-overlay",
    "page", "lan-overlay", "" }
  for index, offer in ipairs(targets) do
    assert(host.reload_target(false, false, false, offer) == expected[index])
  end
  return nil
end

return { cases = cases, shortcuts = shortcuts, precedence = precedence }
