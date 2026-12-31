-- SPDX-License-Identifier: GPL-3.0-or-later

local function open()
  return "catalog"
end

local function handle(screen, event)
  if event == "quit" then host.close() end
  return screen
end

local function compose()
  local crop = host.format("screen.crop")
  host.integer_arg("height", host.integer("height"))
  host.string_arg("crop", crop)
  local heading = host.format("screen.heading")
  host.number_arg("value", 1.25)
  assert(host.format("screen.ratio") == "1.25")
  assert(host.format("screen.crop") == "bean")

  local width = host.text_width("body", heading, "ltr", "Latn", "en")
  local baseline = host.font_ascent("body")
  host.draw_text("body", heading, "ltr", "Latn", "en", (64 - width) // 2, baseline,
                 0xff0000, 0, 0, 64, 48)
  return nil
end

return { open = open, handle = handle, compose = compose }
