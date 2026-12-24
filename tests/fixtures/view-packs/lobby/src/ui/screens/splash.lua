-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(...)
  assert(select("#", ...) == 0)
  host.underlay(0, 0, 1024, 768, 13, 19, 29)
  assert(host.image_list("alternate/filenames.txt") == 2)
  local name = host.image_name(2)
  assert(host.try_image(name, "nearest"))
  host.scaled_image("thumbnail", name, "nearest", 150, 120, 200, 100, "", "")
  host.text("message", "hacker-elite:login.new-user.label", "center", 0, 0, 1024, 60, "", "")
  host.paint_box("fill", 0x233445)
  return ""
end

return {
  open = function(...)
    assert(select("#", ...) == 0)
    return "ready"
  end,
  handle = function() error("No input expected") end,
  compose = compose,
}
