-- SPDX-License-Identifier: GPL-3.0-or-later

local steps = {
  "prepare_social_security",
  "prepare_initialized_computers",
  "prepare_criminal_records",
  "prepare_financial_records",
  "prepare_password_challenges",
  "prepare_player_accounts",
  "prepare_administration",
}

local function prepare()
  for _, step in ipairs(steps) do
    if host.needs_step(step) then host[step]() end
  end
  return nil
end

return {prepare = prepare}
