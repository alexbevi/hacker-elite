-- SPDX-License-Identifier: GPL-3.0-or-later

local function controls()
  local suffix = " " .. host.instance()
  return "passwordbreaker" .. suffix, "passwordbreaker_fill" .. suffix, "passwordbreaker_close" .. suffix
end

local function waiting()
  local body, title, close = controls()
  local x = host.replacement() and 225 or 245
  assert(host.bounds(body, "x") == x)
  assert(host.bounds(title, "x") == x)
  assert(host.bounds(close, "x") == x + host.bounds(body, "w") - 13)
  assert(host.caption(body) == (host.replacement() and "Choose a panel" or "Select target"))
  return nil
end

local function targeted()
  local body, _, close = controls()
  local width = host.replacement() and 208 or 182
  local x = host.bounds(body, "x")
  assert(host.bounds(body, "w") == width)
  assert(host.bounds(close, "x") == x + width - 13)
  assert(host.caption(body) == (host.replacement() and "Choose a panel" or "Select target"))
  return nil
end

return {waiting = waiting, targeted = targeted}
