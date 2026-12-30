-- SPDX-License-Identifier: GPL-3.0-or-later
local commands = (...).console_commands
local key = "hacker-elite:remote.console."

local function open()
  return "/"
end

local function compose(directory)
  host.text("console_title", key .. "title", "panel-label", 20, 30, 405, 15, "", "")
  host.shape("console_border", "text-frame", 20, 45, 405, 325, "", "")
  for i = 0, 20 do
    host.region("console_text " .. i, 22, 50 + 15 * i, 390, 15, "output", "")
    host.region_caption(key .. "blank", "inset-wrapped")
  end
  host.region("console_typehere", 20, 371, 355, 15, "", "")
  host.text("console_post", key .. "post", "button", 375, 371, 50, 15, "", key .. "post.tooltip")
  host.editor("edit", "console_typehere", "text")
  host.inputs("", "console_post")
  return commands.prompt(directory)
end

return { open = open, handle = commands.handle, compose = compose }
