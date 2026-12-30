-- SPDX-License-Identifier: GPL-3.0-or-later

local lan_captions = {"scanning", "links", "finished", "failed", "unavailable"}
local disabler_captions = {"success", "failed"}
local captions = {
  LAN_Scan = lan_captions,
  LAN_Probe = lan_captions,
  LAN_Spoof = lan_captions,
  LAN_Force = lan_captions,
  Proxy_Disable = disabler_captions,
  Firewall_Disable = disabler_captions,
  Decypher = {"working"},
}

local function compose(program)
  for _, caption in ipairs(assert(captions[program], "Unknown progress panel program")) do
    host.require_caption(caption)
  end
  return "caption-requirements"
end

return {
  open = function() return "caption-requirements" end,
  compose = compose,
  handle = function(state) return state end,
}
