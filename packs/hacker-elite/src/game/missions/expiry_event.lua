-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local rule = "missions.expire"
  host.prepare_board_housekeeping(rule)
  host.prune_offer_expiry_logs()
  host.prune_offer_expiry_news()
  host.remove_expired_offers()
  host.reschedule(host.event_deadline(rule))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
