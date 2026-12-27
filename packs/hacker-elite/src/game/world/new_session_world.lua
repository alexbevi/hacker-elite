-- SPDX-License-Identifier: GPL-3.0-or-later

local function prepare(has_late_world, has_warmup, has_contributions)
  host.prepare_actors()
  host.prepare_security_and_mail()
  host.prepare_missions()
  host.assign_company_officials()
  if has_late_world then
    host.prepare_late_world()
  end
  host.prepare_contacts()
  host.prepare_schedule()
  if has_warmup then
    host.finalize_opening()
  end
  if has_contributions then
    host.prepare_mission_contributions()
  end
  return nil
end

return {prepare = prepare}
