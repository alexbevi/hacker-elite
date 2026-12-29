-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("board_precedes_initial_offers", "hacker-elite:session.opening-missions", "")
  return nil
end

local function board_precedes_initial_offers()
  host.expect_call("prepare_board")
  host.expect_call("generate_initial_offers")
  host.prepare(true)

  host.expect_call("prepare_board")
  host.prepare(false)
  return nil
end

return {cases = cases, board_precedes_initial_offers = board_precedes_initial_offers}
