-- SPDX-License-Identifier: GPL-3.0-or-later

local operations = {
  page = "open-page",
  login = "login",
  register = "stage-registration",
  ["gateway-choice"] = "publish-gateway",
  connect = "connect",
  ["retry-explanation"] = "explain",
  ["cancel-explanation"] = "login",
}

local function handle(event, pending, modal, checkpoint)
  if event == "draft-ready" then
    return pending and not modal and "select-gateway:gateway.select" or "stay"
  end
  if event == "gateway-choice" and checkpoint then
    return "stay"
  end
  local operation = operations[event]
  assert(operation, "Unknown public onboarding event")
  return operation
end

return { handle = handle }
