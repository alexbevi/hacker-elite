-- SPDX-License-Identifier: GPL-3.0-or-later

local destinations = {
  bank = { editing = "bank.public-menu", confirmed = "bank.customer-menu" },
  ["stock-market"] = { editing = "stock-market.public-menu", confirmed = "stock-market.menu" },
}

local function handle(service, phase, requested, ...)
  local destination = requested
  if destination == "" then
    destination = assert(assert(destinations[service])[phase])
  end
  for _, offered in ipairs({ ... }) do
    if destination == offered then return destination end
  end
  error("Missing a registration destination")
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
