-- SPDX-License-Identifier: GPL-3.0-or-later

local preparations = table.concat({
  "hud-header", "decypher-panels", "voice-analysers", "notifications",
  "compact-map", "public-service", "lan-navigation", "expanded-map",
  "links-page", "local-pane", "software-launcher", "gateway-layout", "file-tools",
}, " ")

local function order()
  return preparations
end

return {order = order}
