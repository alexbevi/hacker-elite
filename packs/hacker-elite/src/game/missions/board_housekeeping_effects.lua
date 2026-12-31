-- SPDX-License-Identifier: GPL-3.0-or-later

local function apply(prepare)
  prepare()
  host.prune_offer_expiry_logs()
  host.prune_offer_expiry_news()
  host.remove_expired_offers()
end

return {apply = apply}
