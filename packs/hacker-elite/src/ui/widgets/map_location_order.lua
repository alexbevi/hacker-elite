-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(route_count, link_count)
  local included = {}
  local function append(address)
    if address == "" or included[address] then return end
    host.include(address)
    included[address] = true
  end

  for i = 1, route_count do append(host.route(i)) end
  for i = 1, link_count do append(host.link(i)) end
  return "ordered"
end

return { select = select }
