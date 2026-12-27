-- SPDX-License-Identifier: GPL-3.0-or-later

local function replacement()
  local suffix = " " .. host.instance()
  local title = "tutorial_title" .. suffix
  local body = "tutorial_text" .. suffix
  local next_button = "tutorial_next" .. suffix
  local close = "tutorial_close" .. suffix

  assert(host.bounds(title, "x") == 260 and host.bounds(title, "y") == 390)
  assert(host.caption(title) == "Guided Tour")
  assert(host.bounds(body, "x") == 260 and host.bounds(body, "y") == 403)
  assert(host.bounds(close, "x") == 535 and host.bounds(next_button, "x") == 507)
  local prompt = host.prompt()
  host.advance(400)
  assert(host.caption(body) ~= prompt)
  host.advance(200)
  assert(host.caption(body) == prompt)
  host.mouse(next_button, false)
  host.advance(100)
  assert(host.lesson() == "hacker-elite:tutorial.desktop.move")
  host.mouse(close, false)
  host.advance(1)
  assert(not host.exists(title) and not host.exists(body))
  return nil
end

return {replacement = replacement}
