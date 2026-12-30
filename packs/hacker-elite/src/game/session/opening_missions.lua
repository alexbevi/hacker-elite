-- SPDX-License-Identifier: GPL-3.0-or-later

local function prepare(can_generate_offers)
  host.prepare_board()
  if can_generate_offers then
    host.generate_initial_offers("hacker-elite:missions.generate", "hacker-elite:missions.contact-facts")
  end
  return nil
end

return {prepare = prepare}
