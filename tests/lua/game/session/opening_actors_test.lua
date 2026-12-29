-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("actor_index_precedes_history", "hacker-elite:session.opening-actors", "")
  return nil
end

local function expect_actor_preparation()
  host.expect_call("index_actors")
  host.expect_call("prepare_ratings")
  host.expect_call("prepare_connections")
  host.expect_call("prepare_incoming_mail")
end

local function actor_index_precedes_history()
  host.expect_call("prepare_npc_facts")
  expect_actor_preparation()
  host.prepare(true)

  expect_actor_preparation()
  host.prepare(false)
  return nil
end

return {cases = cases, actor_index_precedes_history = actor_index_precedes_history}
