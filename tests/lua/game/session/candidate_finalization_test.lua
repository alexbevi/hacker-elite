-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("candidate_order", "hacker-elite:session.candidate-finalization", "")
  return nil
end

local function check(files, contacts)
  if files then host.expect_call("prepare_files") end
  host.expect_call("prepare_mail")
  host.expect_call("prepare_board")
  host.expect_call("prepare_interest")
  if contacts then host.expect_call("prepare_contacts") end
  host.finalize(files, contacts)
end

local function candidate_order()
  check(true, true)
  check(true, false)
  check(false, false)
  return nil
end

return { cases = cases, candidate_order = candidate_order }
