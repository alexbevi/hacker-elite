-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:events.bank-robbery"

local function cases()
  host.test("resolve_once", target, "")
  return nil
end

local function resolve_once()
  local payload = '{"source_bank":"Fixture","source_account":"001","destination_bank":"","destination_account":"","amount":-1,"attempt_date":5}'
  host.expect_string_flag_result("apply_robbery_outcome", "bank.robbery-outcome", true)
  host.dispatch(payload, 100, 101)
  return nil
end

return { cases = cases, resolve_once = resolve_once }
