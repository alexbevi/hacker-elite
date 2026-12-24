-- SPDX-License-Identifier: GPL-3.0-or-later
local background = 0x0c121c

local function artwork()
  local choices = {}
  for index = 1, host.image_list("loading/filenames.txt") do
    local name = host.image_name(index)
    if name ~= "loading/kris.tif" then
      choices[#choices + 1] = name
    end
  end
  if #choices > 0 then
    return choices[host.random_index(#choices)]
  end
end

local function compose()
  host.region("background", 0, 0, 1024, 768, "", "")
  host.paint_box("fill", background)
  local name = artwork()
  if name and host.try_image(name, "linear") then
    host.scaled_image("backdrop", name, "linear", 0, 0, 1024, 768, "", "")
  end

  host.text("progress", "hacker-elite:ui.load.progress", "center", 0, 712, 1024, 56, "", "")
  host.paint_box("fill", background)
  return ""
end

return {
  open = function() return "ready" end,
  handle = function(state) return state end,
  compose = compose,
}
