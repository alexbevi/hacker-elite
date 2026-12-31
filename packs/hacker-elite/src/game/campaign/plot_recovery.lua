-- SPDX-License-Identifier: GPL-3.0-or-later

local function recover(date, address, version, remaining)
  if remaining ~= 0 or host.campaign_state_get("recovery-gate", 0) ~= 1 or host.campaign_faction() ~= "arunmor" or
    host.special_completed(4) ~= 0 then return nil end

  local deadline = "hacker-elite:plot.revelation-deadline."
  local notice = host.notice(0, "internal@Arunmor.net", deadline .. "arunmor",
    deadline .. "recovered", deadline .. "recovered-details")
  host.publish_notice(notice)
  local arc_contact = host.special_assignment_contact(4) == "internal@ARC.net"
  host.complete_special(4, arc_contact, deadline .. "receipt")
  host.record_campaign_win_code(deadline .. "victory", "ARU")
  host.schedule_scene(date + 3 * 3600, 5, 3)
  return nil
end

local function admits(phase, supported)
  return supported and (phase == "offline" or phase == "shutdown" or phase == "program")
end

return { recover = recover, admits = admits }
