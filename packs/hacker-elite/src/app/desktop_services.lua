-- SPDX-License-Identifier: GPL-3.0-or-later

local function update()
  if host.consume_actions()
      and host.revelation_release()
      and host.report_errors()
      and host.dialler()
      and host.gateway_form()
      and host.prepare_task_views()
      and host.deferred_campaign_tasks()
      and host.tick_tasks()
      and host.refresh_task_views()
      and host.dialogs()
      and host.tooltips() then
    return "updated"
  end
  return "retired"
end

return { update = update }
