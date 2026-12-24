-- SPDX-License-Identifier: GPL-3.0-or-later
local function timing(id, ordinary)
  local button = id .. "_mainmenu"
  assert(host.animating() and host.caption(id) == " " and not host.exists(button))
  host.update(5999)
  assert(host.caption(id) == " ")
  host.update(6000)
  host.update(6500)
  local partial = host.caption(id)
  assert(partial ~= " " and #partial > 0 and not host.exists(button))
  host.update(10999)
  assert(not host.exists(button))
  host.update(11000)
  assert(host.at(button, 984, 728, 32, 32))
  local visible = host.caption(id)
  host.update(40000)
  assert(not host.animating())
  if ordinary then assert(#host.caption(id) > #visible) end
end

local function replacement()
  host.update(8200)
  host.update(8400)
  assert(host.caption("disavowed") ~= " " and not host.exists("disavowed_mainmenu"))
  host.reload(9000)
  assert(not host.exists("disavowed") and host.caption("notice") == " ")
  host.update(9074)
  assert(host.caption("notice") == " ")
  host.update(9075)
  host.update(9175)
  assert(host.caption("notice") == "Connection to the gateway lost.")
  host.update(9199)
  assert(not host.exists("leave"))
  host.update(9200)
  assert(host.at("leave", 892, 736, 16, 16) and not host.animating())
  host.update(30000)
  assert(not host.exists("disavowed_mainmenu"))
  host.reload(4294967280)
  host.update(58)
  assert(host.caption("notice") == " ")
  host.update(59)
  host.update(183)
  assert(not host.exists("leave"))
  host.update(184)
  assert(host.exists("leave") and not host.animating())
end

local function run(variant)
  if variant == "reload" then
    replacement()
  elseif variant == "late" then
    host.update(25678)
    host.update(29999)
    assert(not host.exists("disavowed_mainmenu"))
    host.update(30000)
    assert(host.exists("disavowed_mainmenu"))
  else
    timing(variant == "loss" and "connection_lost" or "disavowed", variant == "ordinary")
  end
  return nil
end

return {run = run}
