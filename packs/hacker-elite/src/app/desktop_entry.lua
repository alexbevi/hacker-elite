-- SPDX-License-Identifier: GPL-3.0-or-later

local forms = {
  booted = "gateway.boot",
  restored = "gateway.restore",
  ["gateway-exchanged"] = "gateway.upgrade",
  ["gateway-recovered"] = "gateway.upgrade",
}

local function handle(reason)
  local form = forms[reason]
  assert(form, "Unknown desktop entry reason")
  if reason == "gateway-recovered" then
    host.reconnect("234.773.0.666")
  end
  return form
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
