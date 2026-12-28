-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch(_, deadline)
  host.prepare_offer_expiry()
  host.prune_offer_expiry_logs()
  host.prune_offer_expiry_news()
  host.remove_expired_offers()
  host.reschedule(host.offer_expiry_deadline(deadline))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
