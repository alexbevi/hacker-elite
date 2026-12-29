-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("order", "hacker-elite:session.registration-flow", "")
  return nil
end

local function order()
  host.expect_call("open_account")
  host.expect_call("set_rank")
  host.expect_call("deliver")
  host.register(true)

  host.expect_call("set_rank")
  host.expect_call("deliver")
  host.register(false)
  return nil
end

return {cases = cases, order = order}
