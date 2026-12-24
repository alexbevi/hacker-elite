-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:public-service.lan-router.view."

local function compose(state, address, initial, count, selected, changed, width, height, bridge)
  assert(count == 2 and not bridge)
  host.text("unknown", prefix .. "unknown", "center", 0, 0, width, height, "", "")
  for i = 1, count do
    local kind = host.value(i, "kind", 0)
    assert(host.number(i, "subnet") == 0)
    host.text("node " .. i, prefix .. "terminal", "center", 0, 0, width, height, "", "")
    host.text("heading " .. i, prefix .. "receiver", "center", 64, 370, 393, 19, "", "")
    host.text("detail " .. i, prefix .. "detail." .. kind, "clipped-body", 64, 389, 393, 30, "", "")
    host.reveal(1000)
  end
  return "form"
end

return {open = function() return "preview" end, handle = function() return "" end, compose = compose}
