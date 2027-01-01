-- SPDX-License-Identifier: GPL-3.0-or-later

local consume_and_report = "consume-actions report-errors"
local consume_report_and_refresh = "consume-actions report-errors task-views"

local services = {
  ["notification-pane"] = consume_and_report,
  ["memory-pane"] = consume_and_report,
  ["composer-edit"] = consume_and_report,
  ["composer-enter"] = consume_and_report,
  ["public-form"] = "consume-actions",
  ["computer-menu"] = consume_and_report,
  ["public-service"] = consume_and_report,
  ["file-tool"] = "report-errors task-views",
  ["ip-lookup"] = consume_report_and_refresh,
  ["remote-page"] = consume_and_report,
  ["remote-page-refresh"] = "consume-actions task-views report-errors",
  password = consume_report_and_refresh,
}

local function order(route)
  local selected = services[route]
  assert(selected, "Unknown early input route")
  return selected
end

return {order = order}
