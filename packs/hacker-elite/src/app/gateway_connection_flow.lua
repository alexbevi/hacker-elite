-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(event, checkpoint)
  if event == "return" then
    return "return"
  end
  assert(event == "complete" or event == "retry", "Unknown gateway connection event")
  if checkpoint == "selected" then
    return "publish"
  end
  if checkpoint == "connected" and event == "retry" then
    return "enter-session"
  end
  return "stay"
end

local function failure(mismatch, cleanup)
  if mismatch then
    return "gateway_mismatch"
  end
  if cleanup then
    return "cleanup_failed"
  end
  return "gateway_failed"
end

return { handle = handle, failure = failure }
