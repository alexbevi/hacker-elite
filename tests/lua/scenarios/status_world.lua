-- SPDX-License-Identifier: GPL-3.0-or-later
local rank = "status_uplinkrating"

local function click(id)
  host.mouse(id, false)
end

local function complete(reject)
  click("hud_status")
  host.tick(5000)
  local control, caption, rating = host.control(rank), host.caption(rank), host.uplink_rating()
  assert(host.contains(caption, "Registered"))
  host.enqueue_completion()
  host.tick(1)
  assert(host.restore_clip())
  assert(host.control(rank) == control and host.caption(rank) == caption and host.save_unchanged())

  local diagnostic = host.diagnostic()
  if reject then
    assert(host.modal() and host.contains(diagnostic, "Rejected scheduled Status preview"), diagnostic)
    assert(host.uplink_rating() == rating and host.world_unchanged() and host.silent())
    assert(host.exists("hud_mission 0") and not host.exists("hud_message 2"))
  else
    assert(not host.modal() and diagnostic == "" and host.uplink_rating() == rating + 1, diagnostic)
    assert(host.exists("hud_message 2") and not host.exists("hud_mission 0"))
    click("hud_status")
    click("hud_status")
    host.tick(6000)
    assert(host.contains(host.caption(rank), "Beginner"))
  end
  return nil
end

return {
  accepted = function() return complete(false) end,
  rejected = function() return complete(true) end,
}
