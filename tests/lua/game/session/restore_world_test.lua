-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:session.restore-world"
  host.test("saved_actors", target, "")
  host.test("missing_npc_facts", target, "")
  return nil
end

local function check_steps(needs_npc_facts)
  if needs_npc_facts then host.expect_call("prepare_npc_facts") end
  for _, step in ipairs({
    "index_actors", "prepare_ratings", "prepare_connections", "prepare_incoming_mail",
    "prepare_security_and_mail", "restore_gateway", "prepare_board", "restore_company_officials",
    "prepare_contacts", "restore_schedule",
  }) do
    host.expect_call(step)
  end
  return host.prepare(needs_npc_facts)
end

return {
  cases = cases,
  saved_actors = function() return check_steps(false) end,
  missing_npc_facts = function() return check_steps(true) end,
}
