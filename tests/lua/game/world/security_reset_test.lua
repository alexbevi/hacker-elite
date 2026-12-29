-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:world.security-reset"

local function cases()
  for _, name in ipairs({"deadline", "preorder", "unchanged_computer", "clean_recovery", "infected_recovery"}) do
    host.test(name, target, "")
  end
  return nil
end

local function deadline()
  local saved = 100001
  assert(host.next_deadline(saved, true) == saved)
  assert(host.next_deadline(saved, false) == saved + 28800)
  return nil
end

local function preorder()
  host.stub_count("computer_count", 3)
  for index = 0, 2 do
    host.stub_index_flag("computer_running", index, false)
  end
  host.expect_binary_integer("name_compare", 1, 0, 1)
  host.expect_binary_integer("name_compare", 2, 0, -1)
  host.expect_integer("check_computer", 0)
  host.expect_integer("check_computer", 2)
  host.expect_integer("check_computer", 1)
  host.sweep()
  return nil
end

local function unchanged_computer()
  host.stub_count("computer_count", 1)
  host.stub_index_flag("computer_running", 0, true)
  host.stub_index_flag("logs_known", 0, true)
  host.stub_index_flag("files_deleted", 0, false)
  host.stub_index_integer("log_extent", 0, 0)
  host.stub_index_integer("system_count", 0, 0)
  host.sweep()
  return nil
end

local function expect_recovery(version, sequence)
  host.stub_index_flag("computer_running", 0, false)
  host.stub_index_flag("revelation_known", 0, true)
  host.stub_index_flag("files_known", 0, true)
  host.stub_index_number("revelation_version", 0, version)
  host.expect_integer_string("recover_in_order", 0, sequence)
  host.check(0)
  return nil
end

local function clean_recovery()
  return expect_recovery(0.0, "report restart clear-infection acknowledge-deletion")
end

local function infected_recovery()
  return expect_recovery(1.25, "restart untrack notify clear-infection acknowledge-deletion")
end

return {
  cases = cases,
  deadline = deadline,
  preorder = preorder,
  unchanged_computer = unchanged_computer,
  clean_recovery = clean_recovery,
  infected_recovery = infected_recovery,
}
