-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("queued", "hacker-elite:progress-panel-dispatch", "")
  return nil
end

local function queued()
  local dispatch = host.progress_input_order
  for program, command in pairs({LAN_Scan = "start", Decypher = "select"}) do
    host.expect_text("enqueue", "close")
    host.expect_text("enqueue", command)
    assert(dispatch(program, false, true, command) == "dispatch")
    host.expect_text("enqueue", command)
    assert(dispatch(program, false, false, command) == "dispatch")
    host.expect_text("enqueue", "close")
    assert(dispatch(program, false, true, "") == "dispatch")
    assert(dispatch(program, true, true, command) == "dispatch")
    assert(dispatch(program, false, false, "") == "dispatch")
  end
  return nil
end

return {cases = cases, queued = queued}
