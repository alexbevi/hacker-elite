-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(operation, eligibility)
  assert(operation == "ending" and eligibility == "eligible", "Expected an eligible Disavowed ending")
  return "hide"
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
