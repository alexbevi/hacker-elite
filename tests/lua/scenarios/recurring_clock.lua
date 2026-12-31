-- SPDX-License-Identifier: GPL-3.0-or-later

local interest_period = 30 * 86400
local balances_after_interest = {3050, 3151}

local function run(custom)
  local head_delay, time_after_head, cursor_lag = 1, 1, 1
  if custom then
    head_delay, time_after_head, cursor_lag = 3, 2, 2
  end

  assert(host.loan() == 3000, "Expected the opening loan")
  for _, balance in ipairs(balances_after_interest) do
    local deadline = host.deadline()
    local shifted = deadline + head_delay
    for _ = 1, 512 do
      host.tick()
      if host.date() > deadline then break end
      host.dispatch()
    end
    assert(host.deadline() == shifted, string.format(
      "At date %d expected interest head %d, got %d", host.date(), shifted, host.deadline()))
    assert(host.date() == shifted + time_after_head)
    assert(host.cursor() == host.date() - cursor_lag)

    host.restore()
    assert(host.deadline() == shifted)
    assert(host.date() == shifted + time_after_head)
    assert(host.cursor() == host.date() - cursor_lag)

    host.dispatch()
    assert(host.deadline() == shifted + interest_period)
    assert(host.loan() == balance, "Interest was not applied exactly once")
  end
  return nil
end

return {run = run}
