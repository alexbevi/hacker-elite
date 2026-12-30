-- SPDX-License-Identifier: GPL-3.0-or-later

local transfer_feedback = {
  ["access-denied"] = "access",
  ["proxy-denied"] = "proxy",
  unsupported = "unsupported",
}

local function empty()
  return ""
end

local function handle(state, mode, outcome)
  if outcome == "invalid-amount" then
    host.command("feedback", "invalid")
  elseif mode == "transfer" then
    if outcome == "transferred" then host.command("result", "success")
    elseif outcome == "refused" then host.command("result", "failure")
    else host.command("feedback", assert(transfer_feedback[outcome])) end
  elseif outcome == "borrowed" or outcome == "repaid" then
    host.command("result", "success")
  elseif outcome == "stale-quote" then
    host.command("feedback", "stale")
  else
    host.command("feedback", "declined")
  end
  return state
end

return {open = empty, handle = handle, compose = empty}
