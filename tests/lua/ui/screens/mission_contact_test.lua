-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("questions", "hacker-elite:mission-contact", "")
  host.test("return_to_board", "hacker-elite:mission-contact", "")
  return nil
end

local function questions()
  local state = host.open()
  for _, choice in ipairs({"money-reason", "target", "security", "more-money",
      "half-upfront", "all-upfront", "agree", "refuse"}) do
    assert(host.resolve(state, choice, false, "") == state)
    assert(host.command() == "ask" and host.argument() == choice)
  end
  for _, input in ipairs({"escape", "return", "board", "agreed"}) do
    assert(host.resolve(state, input, true, "") == "" and host.command() == "")
  end
  return nil
end

local function return_to_board()
  local state = host.open()
  for _, outcome in ipairs({"agreed", "refused"}) do
    assert(host.resolve(state, "", true, outcome) == state)
    assert(host.command() == "board" and host.argument() == "")
  end
  return nil
end

return { cases = cases, questions = questions, return_to_board = return_to_board }
