-- SPDX-License-Identifier: GPL-3.0-or-later
local own = "org.example.mission-board:"
return {
  initialize = function(next_id, date)
    host.bank()
    for _, offset in ipairs({0, 4}) do
      local id = host.offer(date - offset, 2, 3, 1, 1, 25,
        own .. "employer", "internal@Uplink.net", own .. "description", own .. "public",
        own .. "assigned", "128.185.0.4", "Uplink test data", "Uplink test data")
      host.offer_link(id, "128.185.0.4")
      host.offer_integer(id, "public-details", "payment", 25)
      host.offer_text(id, "public-details", "label", "copy")
      host.offer_reference(id, "public-details", "rank", own .. "rank")
    end
    return nil
  end,
  -- This deliberate custom difference makes the offers visible one rank earlier.
  visible = function(rank, minimum) return rank + 1 >= minimum end,
}
